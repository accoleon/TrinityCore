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

#include "BotGatherProjection.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

struct BotDungeonRun;

namespace BotDungeonPrepRules { struct BossDemand; }
namespace BotDungeonRoute { struct Route; }
class BotInstanceController;
class Creature;
class InstanceMap;
class Player;
class Unit;

/// The gather capacity lane of the instance controller: how many of a chained gather's route pulls (`bot_dungeon_pull_chain`,
/// the guide's route) the party takes in one pull. The route's gather is the ceiling; the lane starts at the pack of the pull's
/// head and adds the route's packs in route order (closed over the creature assistance radius: a pack standing that close to a
/// taken creature is taken with it) while the projected fight's chance of a death stays under what the party lives with, and leaves the rest to the next
/// pull(s): the chain stays open, so the next commit on a pack left over gathers what is left of it through the same test. When
/// even the head's pack fails, it is taken as a `forced` choice. The gather of a route given to the party is taken whole by a complete party
/// (`BotDungeonPrepRules::GivenGatherWhole`).
///
/// Damage: the party's draw time (the first creature fighting to the pack stacked on the tank), then `D(n) = seed × M × n^a` on
/// n stacked creatures (lust while ready; the damage dealers' major cooldowns when ready at the stand; a `FOCUS_SHARE` on the
/// creature with the most health), where seed is the members' `BotOutputModel`
/// single-target rate and M, a are fitted to the party's own damage at N stacked creatures (the seed curve as the prior).
///
/// Survival: the chance that a member dies before the kill, under `MAX_DEATH_CHANCE`. Each creature alive hits the members at its entry's rates
/// (`bot_gather_incoming`, per entry and key level: damage a creature-second on the tank and on the other members), times the
/// party's learned share that reaches health (the tank's Stagger and absorbs), and every second's loss beyond the healing adds its chance of a
/// death (`BotGatherProjection::DeathsPerSec`). A member's own healing follows the damage the party deals; the rest is the need the party's
/// healing capacity answers, and what the capacity misses empties the pools (`BotGatherProjection`). The interruptible casts of the creatures are walked one by one against the party's interrupts and stops
/// (`BotGatherProjection::CastClock`): what finishes takes health, gives the creatures health back or takes control. A waypoint patrol that walks into the fight counts from the second it arrives. Creatures the party still
/// fights as it chooses (`Run::PullState::Leftover`) are in its reach from the start at the health they have, and the members
/// start at the health they have.
///
/// Learning: every fight (a segment: the first creature fighting the party to the last, or the tank's death) is sampled once a
/// second: the damage every member takes per source creature entry (`NoteIncoming`, a summon credited to its summoner), the
/// creatures of each entry fighting, the members' health lost and healing received (`BotHealPredict`), the creatures' health
/// lost by the count of the stand. At its end (`Bot.Dungeon.GatherLearn` 0: the rows stay as they were loaded) the entry rows (shared by every party, written back as `source` = 'learned'), the
/// party's reach shares, healing, shares and curve move toward what was seen.
///
/// The entry rows are every party's. What depends on who fights has rows of its own: the tank's by its specialization and key level
/// (`bot_gather_tank`), the healing and the other members' loss by the healer's (`bot_gather_healer`); a fight writes back only its own.
///
/// Rows: `Group.pull.capacity` result `decide` (every candidate's size, projected kill, survival and chance of a death, the weakest member, the
/// chosen size and the reason; `refused` each pack left with its entries and why; `members` the chosen candidate's projection per member), `outcome` (the decision's projected
/// against measured kill time, incoming and damage; `members` each member's lowest health and death time), `learn` (a
/// segment's measurement and the model after it) and `incoming` (one entry row's update).
class TC_GAME_API BotGatherCapacity
{
public:
    static constexpr uint32 CURVE_MAX = 24;

    struct Model
    {
        bool Seeded = false;
        double DamageMult = 1.0;        // M: the party's damage in a stand on one creature over its seeded projection
        unsigned Away = 0;              // damage dealers out on an errand as `Choose` or `FitsBeside` begins, until AwaySec
        double AwaySec = 0.0;
        double AoeExp = 0.6;            // a: the exponent of its damage over the creature count of the stand
        std::array<double, CURVE_MAX + 1> CurveDamage = { };   // per count of a stand: the measured damage over the seed
        std::array<double, CURVE_MAX + 1> CurveSec = { };
        double DrawSec = 0.0;           // from the first creature fighting to a gather of several packs stacked on the tank
        double DrawWeight = 0.0;
        uint32 TankSpec = 0;            // whose row Tank is (`bot_gather_tank`): another tank starts from its own
        BotGatherProjection::TankKit Tank;
        double TankReachWeight = 0.0;
        uint32 HealerSpec = 0;          // whose row the healing, OtherReach and OtherSpread are (`bot_gather_healer`)
        double OtherSpread = 0.0;       // `TankKit::Spread` of a member beside the tank
        double OtherReach = 0.0;        // the same for the other members
        double OtherReachWeight = 0.0;
        double InflowPerHealth = 0.0;   // raw tank incoming a second per unit of maximum health: the fallback for an entry without a row
        double PartyHeal = 0.0;         // the healing capacity: what the members receive from one another a second, at most
        double PartyHealWeight = 0.0;
        double TankSelf = 0.0;          // the share of its health lost the tank heals back itself
        double TankSelfWeight = 0.0;
        double OtherSelf = 0.0;         // the same for the other members
        double OtherSelfWeight = 0.0;
        double TankOwnWeight = 0.0;     // of Tank.HealTaken
        double OtherOwn = 1.0;          // the other members' own healing together, overhealing included, over `BotGatherProjection::OwnHealing`
        double OtherOwnWeight = 0.0;
        double MaxChance = BotGatherProjection::MAX_DEATH_CHANCE;   // the chance of a death this fight may have
        double Scale = 1.0;             // of MaxChance, what the party lives with: a wipe on a chosen gather shrinks it, a kill without a death grows it
        std::map<ObjectGuid, double> Share;   // bot-state: owner Model - a non-tank member's share of the non-tank incoming
        double ShareWeight = 0.0;
        uint32 Segments = 0;
    };

    // EnragedSec: CreatureSec, each second times what an enrage makes of the creature's damage; TankSec: the same with a drawn creature's
    // seconds until the stand at its tank's `TankKit::DrawShare`; Spike: the most one of
    // its creatures alone took from a member other than the tank within SPIKE_SEC
    struct EntryAcc { double Tank = 0.0; double Other = 0.0; double CreatureSec = 0.0; double EnragedSec = 0.0; double TankSec = 0.0; double Spike = 0.0; };
    struct MemberAcc { double Raw = 0.0; double Casts = 0.0; double Lost = 0.0; double Heal = 0.0; double SelfHeal = 0.0; double OwnHeal = 0.0; float MinPct = 100.0f; bool Died = false; };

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
        bool Boss = false;              // an encounter's boss fought in it
        double HealSum = 0.0;           // healing the members received from one another
        BotGatherProjection::HealingSeen Healing;
        uint32 Tick = 0;
        std::map<std::pair<ObjectGuid, ObjectGuid>, std::deque<std::pair<uint32, double>>> Spikes;   // bot-state: owner Segment - (member, source creature) -> (tick, damage)
        std::map<ObjectGuid, uint64> LastHealth;   // bot-state: owner Segment
        std::map<uint32, EntryAcc> Entries;
        std::map<ObjectGuid, MemberAcc> Members;   // bot-state: owner Segment
        bool Stands = false;            // the last sample was one of a stand (`BotGatherProjection::ShowsStand`),
        std::size_t Fighting = 0;       // with this many creatures
        std::array<double, CURVE_MAX + 1> StackRemoved = { };
        std::array<double, CURVE_MAX + 1> StackSec = { };
        std::array<double, CURVE_MAX + 1> StackSeed = { };
    };

    struct MemberProj { ObjectGuid Guid; std::string Name; char Role = 'd'; double Incoming = 0.0; double Pool = 0.0; double Chance = 0.0; double Survival = -1.0; };   // Chance: of its death to the kill; Survival: the second the party's passes the limit, on the member with the largest part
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
        uint32 Packs = 0;
        double ProjKillSec = 0.0;
        double ProjDrawSec = 0.0;
        double ProjSurvSec = 0.0;
        double ProjChance = 0.0;        // the chance of a death to the projected kill
        double ProjInflow = 0.0;        // the members' projected health loss a second with every chosen creature alive
        double ProjDamage = 0.0;        // the party's projected damage a second at the chosen size, stacked
        double ProjMean = 0.0;          // the chosen creatures' health over the projected kill: the damage a second of the whole fight
        std::vector<MemberProj> Proj;
        std::set<ObjectGuid> Creatures;   // bot-state: owner Decision
        std::set<ObjectGuid> Beside;      // bot-state: owner Decision - what the party still fought when it chose
        /// A creature the choice counted with a chance, from the second of the gather it may come.
        struct Expected
        {
            ObjectGuid Guid;
            float Chance = 0.0f;
            float Sec = 0.0f;
            uint32 Together = 0;
        };
        std::vector<Expected> Joins;      // bot-state: owner Decision
        std::map<ObjectGuid, MemberSeen> Seen;   // bot-state: owner Decision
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
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner Board - by group, dropped when its run ends
    };

    /// The question what of a gather the party would take now beside the creatures it is \a Fighting, \a Head's pack first: `Choose` answers it with
    /// the rules of the commit that follows and changes nothing. \a Taken is empty when nothing of it may come, \a Why says what refused then.
    struct Asked
    {
        std::vector<Creature*> Fighting;
        Creature const* Head = nullptr;
        std::vector<Creature*> Taken;
        std::string Why;
        double KillSec = -1.0;
        double SurvSec = -1.0;
        double Chance = -1.0;       // of a death in the one fight; of the refused one when nothing is taken
        double FoughtSec = 0.0;     // as `EitherWay`'s
        double ArriveSec = 0.0;
    };

    /// The commit of a chained gather on \a tank's \a run: trims \a spawns (the chain's spawns in ordinal order) to the route
    /// pulls the party takes now. True when the gather was trimmed (the chain stays open for the rest).
    /// Beside a fight a pack is taken only when the creatures fought are nearly dead as the tank reaches the gather
    /// (`BotDungeonPrepRules::FoughtHolds`) and the chance of a death holds the limit; past the limit only beside nearly dead ones (`NearlyDead`),
    /// where the gather is the fight it would be on its own. \a asked: nothing is committed.
    static bool Choose(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 chain, std::vector<uint64>& spawns,
        BotDungeonRoute::Route const* route, uint32 now, Asked* asked = nullptr);
    /// The controller's tick: once a second, every run's fight sample, the open decision's outcome and the model's update.
    static void Track(BotInstanceController& controller, InstanceMap* map);
    /// One creature's damage on a player in a dungeon (`BotHealPredict::OnEnemyDamage`: after armor, before absorbs), tallied per
    /// victim and source entry until the victim's party's next sample (any map thread). \a spell: what dealt it (0: a swing); the damage of
    /// an interruptible cast (`BotRotationMgr::IsInterruptibleCast`) counts for the entry's spike, not for its rates.
    static void NoteIncoming(Unit const* attacker, Unit const* victim, uint64 amount, uint32 spell);
    /// A player's effective healing on itself in a dungeon, tallied until its party's next sample (any map thread).
    static void NoteSelfHeal(Unit const* healer, Unit const* target, uint64 gain);
    /// A player's healing on itself in a dungeon with the overhealing, tallied like `NoteSelfHeal`'s.
    static void NoteOwnHealing(Unit const* player, uint64 amount);
    /// Whether \a creature's spike without any healing (`bot_gather_incoming.other_spike`) alone takes the whole health of a living member of
    /// \a group other than the tank: the damage dealers strike it first (`BotGatherProjection::StruckBefore`).
    static bool TakesWholePool(Unit const* creature, Group const* group);
    /// What killing \a creature alone costs the party: the health it takes from the members (its entry's rates over the time the
    /// party's single-target damage needs for its health), over the members' maximum health.
    static double PullCost(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, Creature const* creature);
    /// Whether \a tank's party lives through the \a next pack brought to the creatures it is \a fighting: the fighting ones at the
    /// health they have, the next ones after the tank's walk to them and the draw, the members' pools as they are now.
    /// \a killSec: the projected kill; \a survSec: the second the chance of a death passes what the party lives with (-1: it does not);
    /// \a partySpikes: whether two creatures whose casts strike every member would meet, which no projection passes.
    /// \a either: the party fights \a next either way, beside the fight or after it (the route's next pull): it is taken too when it adds next to
    /// nothing to the chances of both fights on their own (`BotGatherProjection::TakesTogether`), or saves more than what it adds costs
    /// (`BotGatherProjection::WorthTogether`). Gets those chances.
    struct EitherWay
    {
        double Chance = -1.0;       // of a death in the one fight (-1: none was projected)
        double Added = -1.0;        // of it, what the one fight adds (-1: the limit passed it, or no fight of its own was projected)
        double SavedSec = 0.0;      // what it saves over both fights apart (0: as `Added`)
        bool Waits = false;         // the key can spare the seconds of both fights apart (`BotGatherSpare::Waits`)
        double SpareSec = 0.0;      // what the key can spare,
        double ShareSec = 0.0;      // and the part of it for this pull
        bool Passes = false;        // the one fight holds the limit by itself
        double FoughtSec = 0.0;     // the second by which the creatures fought now are dead in the one fight (`BotDungeonPrepRules::FoughtSec`),
        double ArriveSec = 0.0;     // and the one the tank is at the next pack
    };
    static bool FitsBeside(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, std::vector<Creature*> const& fighting,
        std::vector<Creature*> const& next, double& killSec, Position const* place = nullptr, double* survSec = nullptr, bool* partySpikes = nullptr, EitherWay* either = nullptr);
    /// How many of the creatures \a tank's party is \a fighting are still alive when it has walked to \a next.
    static std::size_t LivingAtArrival(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, std::vector<Creature*> const& fighting,
        Creature const* next);
    /// What the keystone of \a run can spare now and how much of its route is ahead (`BotGatherSpare`, `bot_dungeon_pace`). Without a keystone, or
    /// a row for the route, nothing is known and nothing is spent.
    struct Spare
    {
        bool Known = false;
        double Sec = 0.0;
        double Pace = 0.0;          // our seconds over the log's for the rest
        double LeftSec = 0.0;       // the log's seconds for the rest
        double RouteLeft = 1.0;     // the share of the enemy forces and bosses still ahead
    };
    static Spare SpareOf(Player const* tank, BotDungeonRun const& run);
    /// The projection of a \a pack fought on beside \a boss, which comes to it in \a arriveSec, until the pack is dead
    /// (`BotGatherProjection::BossTakesPack`, `WorthBesideBoss`). A boss without a row never fits. The chances are -1 where nothing was projected.
    struct BossFit
    {
        bool Fits = false;
        double KillSec = -1.0;      // the pack is dead
        double Chance = -1.0;       // of a death until then
        double TankChance = -1.0;   // of the tank's
        double Added = -1.0;        // over that of the boss alone in the same seconds
        double SavedSec = 0.0;      // what the one fight saves over the pack's own and the boss after it
        bool Waits = false;         // the key can spare that, so the pack is fought first (`Fits` is false then)
        double SpareSec = 0.0;      // what the key can spare
    };
    /// \a ahead: the pack is not fought yet, and the members are projected at their full health.
    static BossFit FitsBoss(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, std::vector<Creature*> const& pack,
        Creature const* boss, double arriveSec, bool ahead);
    /// What \a boss asks of the healers of \a tank's party at the run's key: its row's damage against the members' health, its health and that of
    /// the living \a pack against the party's damage. Without a row, or before the party's damage is known, all 0.
    static BotDungeonPrepRules::BossDemand DemandOf(BotInstanceController& controller, Player* tank, BotDungeonRun const& run,
        Creature const* boss, std::vector<Creature*> const& pack);
    /// Whether \a tank's party lives through the fight it is in or draws now (the open decision's living creatures and what fights
    /// the party) with a creature of \a entry, not on the map yet, that joins it in \a arriveSec, at the
    /// stand while a gather is drawn, from the health the members have.
    /// \a killSec: the projected kill; \a survSec: the second the chance of a death passes what the party lives with (-1: it does not).
    static bool FitsCalled(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, uint32 entry, double arriveSec, uint32 now,
        double& killSec, double& survSec);
    /// The gather \a tank draws or stands in, second by second from \a now to its projected kill: what is left of it at the health it has, the enrages it
    /// carries and those its deaths give, less what the party takes off. \a joins: the second each creature it has yet to draw joins at; \a standSec: until
    /// the stand (0: it stands). \a bodies: whose `TankSecond::Members` are. Empty without an open decision.
    static std::vector<BotGatherProjection::TankSecond> TankAhead(BotInstanceController& controller, Player* tank, BotDungeonRun const& run,
        std::map<ObjectGuid, float> const& joins, double standSec, uint32 now, std::vector<ObjectGuid>* bodies = nullptr);
    /// The damage a second \a entry lands on the tank at \a key (its row, scaled from the nearest level), and on the \a others
    /// together; false without a row.
    static bool TankIncoming(uint32 entry, uint32 key, double& perSec, double* others = nullptr);
    /// What \a creature summons again and again that the guide has killed first, with the health each has; not the prisons it puts on members.
    static std::vector<BotGatherProjection::Summon> Summons(Creature const* creature);
    /// The damage a second each of \a creatures stacked creatures takes from \a bot's \a members, by the party's fitted curve.
    static double DamagePerCreature(Player* bot, std::vector<Player*> const& members, std::size_t creatures);
    /// The damage a second \a member of \a bot's party deals to one creature it strikes.
    static double StrikeDamage(Player* bot, Player* member);
    /// The health \a creature still has to lose, its shields included.
    static double HealthLeft(Creature const* creature);
    /// The seconds until \a creatures are dead at the damage of the living damage dealers of \a tank's party, who stay with them while it is away
    /// (`BotFinish::EndSec`).
    static double EndSec(Player* tank, std::vector<Creature*> const& creatures, bool butOne = false);
    /// Read `characters.bot_gather_incoming`, `bot_gather_tank`, `bot_gather_healer` and `bot_dungeon_pace` (boot).
    static void LoadIncoming();
    /// True while \a group's open decision is `forced` (its creatures in \a creatures when given).
    static bool ForcedFight(BotInstanceController& controller, ObjectGuid group, std::set<ObjectGuid> const** creatures = nullptr);
    /// The chance of a death \a group's open decision about the gather of \a chain was made at; 0 without one.
    static double BegunAt(BotInstanceController& controller, ObjectGuid group, uint32 chain);
    /// The projected time left to the kill of \a group's open decision (its projected kill less the time since its first
    /// creature fought), at least 1 s; negative when no decision is open.
    static double KillLeftSec(BotInstanceController& controller, ObjectGuid group, uint32 now);
    /// \a group's last forecast of the forced route pulls ahead (null when none was made in the last FORECAST_STALE_MS).
    static Ahead const* ForcedAhead(BotInstanceController& controller, ObjectGuid group);
    /// The damage a second of \a group's living \a members on one creature: the seeded rates times the party's learned factor.
    static double PartyDamage(BotInstanceController& controller, ObjectGuid group, std::vector<Player*> const& members);
    /// What \a group's \a members other than the tank heal themselves a second, together, while the party strikes one creature
    /// (`BotGatherProjection::OwnHealing` times the party's learned factor).
    static double OthersOwnHealing(BotInstanceController& controller, ObjectGuid group, std::vector<Player*> const& members);

private:
    static void Forecast(Party& party, Player* tank, BotDungeonRun& run, uint32 now);
    static void Sample(Party& party, Player* tank, BotDungeonRun& run, uint32 now);
    static void Learn(Party& party, Player* tank, BotDungeonRun& run, uint32 now);
};

// The board under a name a header declares without this one.
struct BotGatherBoard : BotGatherCapacity::Board { };

#endif // TRINITYCORE_BOT_GATHER_CAPACITY_H
