/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_GATHER_CAPACITY_H
#define TRINITYCORE_BOT_GATHER_CAPACITY_H

#include "BotDungeonMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;
class Unit;

/// The gather capacity lane of the instance controller: how many of a chained gather's route pulls (`bot_dungeon_pull_chain`,
/// the guide's route) the party takes in one pull. The route's gather is the ceiling; the lane takes the largest prefix of its
/// packs, in route order (closed over the creature assistance radius: a later pack standing that close to a taken creature is
/// taken with it), whose projected kill time times `KILL_MARGIN` is inside every member's projected survival time, and leaves
/// the rest to the next pull(s): the chain stays open, so the next commit on a pack left over gathers what is left of it
/// through the same test. When even the head's pack fails, it is taken as a `forced` choice.
///
/// Kill time: the party's draw time (the first creature fighting to the pack stacked on the tank) plus a fight stepped in
/// 0.5 s with the party's damage `D(n) = seed × M × n^a` on n stacked creatures (lust while ready; a `FOCUS_SHARE` on the
/// lowest), where seed is the members' `BotOutputModel` single-target rate and M, a are fitted to the party's own damage at N
/// stacked creatures (the seed curve as the prior).
///
/// Survival: every member's incoming damage with every candidate creature alive, from the creature entries' rates in
/// `bot_gather_incoming` (per entry and key level: damage a creature-second on the tank, and on the other members, the
/// non-tanks' shares learned per member), times the party's learned share of it that reaches health (the tank's Stagger and
/// absorbs) and `BURST`; against the party's healing received a second (the healer's throughput, cut to its regeneration
/// share once its mana runs out), spread over the members by their incoming, and each member's maximum health plus what its
/// ready defensive cooldowns prevent. A member's survival is its pool over its net loss.
///
/// Learning: every fight (a segment: the first creature fighting the party to the last, or the tank's death) is sampled once a
/// second: the damage every member takes per source creature entry (`NoteIncoming`, a summon credited to its summoner), the
/// creatures of each entry fighting, the members' health lost and healing received (`BotHealPredict`), the creatures' health
/// lost by stacked count. At its end the entry rows (shared by every party, written back as `source` = 'learned'), the
/// party's reach shares, healing, shares and curve move toward what was seen.
///
/// Rows: `Group.pull.capacity` result `decide` (every candidate's size, projected kill and survival, the weakest member, the
/// chosen size and the reason; `members` the chosen candidate's projection per member), `outcome` (the decision's projected
/// against measured kill time, incoming and damage; `members` each member's lowest health and death time), `learn` (a
/// segment's measurement and the model after it) and `incoming` (one entry row's update).
class TC_GAME_API BotGatherCapacity
{
public:
    static constexpr uint32 CURVE_MAX = 24;

    struct Model
    {
        bool Seeded = false;
        double DamageMult = 1.0;        // M: the party's stacked damage on one creature over its seeded projection
        double AoeExp = 0.6;            // a: the exponent of its damage over the stacked creature count
        std::array<double, CURVE_MAX + 1> CurveDamage = { };   // per stacked count: the measured damage over the seed
        std::array<double, CURVE_MAX + 1> CurveSec = { };
        double DrawSec = 0.0;           // from the first creature fighting to the gather stacked on the tank
        double DrawWeight = 0.0;
        double TankReach = 0.0;         // the tank's health lost over the raw incoming its rows project
        double TankReachWeight = 0.0;
        double OtherReach = 0.0;        // the same for the other members
        double OtherReachWeight = 0.0;
        double InflowPerHealth = 0.0;   // raw tank incoming a second per unit of maximum health: the fallback for an entry without a row
        double PartyHeal = 0.0;         // healing the members receive a second under pressure
        double PartyHealWeight = 0.0;
        double Scale = 1.0;             // the healing scale: a wipe on a chosen gather shrinks it, a clean kill grows it
        std::map<ObjectGuid, double> Share;   // a non-tank member's share of the non-tank incoming
        double ShareWeight = 0.0;
        uint32 Segments = 0;
    };

    struct EntryAcc { double Tank = 0.0; double Other = 0.0; double CreatureSec = 0.0; };
    struct MemberAcc { double Raw = 0.0; double Lost = 0.0; double Heal = 0.0; float MinPct = 100.0f; bool Died = false; };

    struct Segment
    {
        bool Open = false;
        uint32 StartMs = 0;
        uint32 Samples = 0;
        uint32 Empty = 0;
        double Removed = 0.0;           // health the fighting creatures lost
        double CountSum = 0.0;
        double HealthSum = 0.0;         // Σ fighting creatures' maximum health, summed per sample
        double PartyPctSum = 0.0;       // the members' mean health per sample, summed
        float MemberMinPct = 100.0f;
        double TankPctSum = 0.0;
        float TankMinPct = 100.0f;
        bool TankDied = false;
        std::map<ObjectGuid, uint64> LastHealth;
        std::map<uint32, EntryAcc> Entries;
        std::map<ObjectGuid, MemberAcc> Members;
        std::array<double, CURVE_MAX + 1> StackRemoved = { };
        std::array<double, CURVE_MAX + 1> StackSec = { };
        std::array<double, CURVE_MAX + 1> StackSeed = { };
    };

    struct MemberProj { ObjectGuid Guid; std::string Name; char Role = 'd'; double Incoming = 0.0; double Pool = 0.0; double Survival = -1.0; };
    struct MemberSeen { float MinPct = 100.0f; double DeathSec = -1.0; };

    struct Decision
    {
        bool Open = false;
        uint32 Chain = 0;
        uint32 Seq = 0;
        uint32 MadeMs = 0;
        uint32 FirstFightMs = 0;
        uint32 StackedMs = 0;
        uint32 Chosen = 0;
        uint32 Ceiling = 0;
        double ProjKillSec = 0.0;
        double ProjDrawSec = 0.0;
        double ProjSurvSec = 0.0;
        double ProjInflow = 0.0;        // the members' projected health loss a second with every chosen creature alive
        double ProjDamage = 0.0;        // the party's projected damage a second at the chosen size, stacked
        std::vector<MemberProj> Proj;
        std::set<ObjectGuid> Creatures;
        std::map<ObjectGuid, MemberSeen> Seen;
        bool Forced = false;            // even the head's pack fails: the cooldown plan spends on this pull
        uint32 Samples = 0;
        double Removed = 0.0;
        double InflowSum = 0.0;
        double CountSum = 0.0;
        float TankMinPct = 100.0f;
    };

    /// The route pulls ahead of a run whose packs fail alone (each will be a `forced` decision when the party reaches it),
    /// projected with the party's model and its state now.
    struct Ahead
    {
        uint32 ComputedMs = 0;
        uint32 FromPull = 0;            // the route pulls after this one were tested
        std::vector<uint32> Pulls;      // the failing route pulls, in route order
        float X = 0.0f, Y = 0.0f;       // the first failing pack's centre
        double KillSec = -1.0;          // the first failing pack's projected kill and survival
        double SurvSec = -1.0;
        std::string Emitted;            // the last `ahead` row's pulls
    };

    struct Party
    {
        Model Fit;
        Segment Fight;
        Decision Open;
        Ahead Forecast;
        uint32 Decisions = 0;
    };

    struct Board
    {
        uint32 LastTrackMs = 0;
        std::map<ObjectGuid, Party> Parties;   // bot-state: kept group-keyed (no bot guid), dropped when its run ends
    };

    /// The commit of a chained gather on \a tank's \a run: trims \a spawns (the chain's spawns in ordinal order) to the route
    /// pulls the party takes now. True when the gather was trimmed (the chain stays open for the rest).
    static bool Choose(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 chain, std::vector<uint64>& spawns,
        BotDungeonRoute::Route const* route, uint32 now);
    /// The controller's tick: once a second, every run's fight sample, the open decision's outcome and the model's update.
    static void Track(BotInstanceController& controller, InstanceMap* map);
    /// One creature's damage on a player in a dungeon (`BotHealPredict::OnEnemyDamage`: after armor, before absorbs), tallied per
    /// victim and source entry until the victim's party's next sample (any map thread).
    static void NoteIncoming(Unit const* attacker, Unit const* victim, uint64 amount);
    /// Read `characters.bot_gather_incoming` (boot).
    static void LoadIncoming();
    /// True while \a group's open decision is `forced` (its creatures in \a creatures when given).
    static bool ForcedFight(BotInstanceController& controller, ObjectGuid group, std::set<ObjectGuid> const** creatures = nullptr);
    /// The projected time left to the kill of \a group's open decision (its projected kill less the time since its first
    /// creature fought), at least 1 s; negative when no decision is open.
    static double KillLeftSec(BotInstanceController& controller, ObjectGuid group, uint32 now);
    /// \a group's last forecast of the forced route pulls ahead (null when none was made in the last FORECAST_STALE_MS).
    static Ahead const* ForcedAhead(BotInstanceController& controller, ObjectGuid group);

private:
    static void Forecast(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    static void Sample(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    static void Learn(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now);
};

#endif // TRINITYCORE_BOT_GATHER_CAPACITY_H
