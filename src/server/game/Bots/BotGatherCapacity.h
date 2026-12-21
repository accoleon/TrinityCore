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
#include <map>
#include <set>
#include <string>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;

/// The gather capacity lane of the instance controller: how many of a chained gather's route pulls (`bot_dungeon_pull_chain`,
/// the guide's route) the party takes in one pull. The route's gather is the ceiling; the lane takes the largest prefix of its
/// route pulls, in route order (closed over the creature assistance radius: a later route pull standing that close to a
/// taken creature is taken with it), whose projected kill time times `KILL_MARGIN` is inside its projected survival time (the
/// tank's maximum health over its net loss with every creature alive; none when the sustain covers it) and whose stepped
/// fight at the margined damage never empties the tank's pool,
/// and leaves the rest to the next pull(s): the chain stays open, so the next commit on a pack left over gathers what is
/// left of it through the same test.
///
/// The projection steps the fight in 0.5 s: the party's damage `D(n) = Σ member damage × n^AOE_EXP` (lust while ready) is
/// spread over the living creatures (a `FOCUS_SHARE` on the lowest), the tank's incoming damage is `BURST × k × Σ living
/// creatures' maximum health` (a creature's hit scales with its health: key level and Fortified scale both alike), its
/// sustain `S` (healing and self-healing received a second) offsets it, and its maximum health is the pool. The member damage
/// is seeded from `BotOutputModel` (each member's single-target rate times `SEED_DAMAGE_FACTOR`), k from the +24 first stand
/// of the reference route (`SEED_INFLOW_PER_CREATURE` at +24, scaled by the key's level multiplier), S as `SEED_SUSTAIN_PCT`
/// of the tank's maximum health. Every fight of the run (a segment: from the first creature fighting the party to the last,
/// or the tank's death) is measured once a second - health the creatures lose, the tank's damage taken and healing received
/// (`BotHealPredict`) - and moves the three toward what was seen. A wipe on a gather the lane chose shrinks the party's
/// sustain scale; a clean kill grows it back toward 1.
///
/// Rows: `Group.pull.capacity` result `decide` (every candidate's size, projected kill and survival, the chosen size and the
/// reason), `outcome` (the decision's projected against measured kill time, incoming damage and party damage) and `learn`
/// (a segment's measurement and the model after it).
class TC_GAME_API BotGatherCapacity
{
public:
    struct Model
    {
        bool Seeded = false;
        double DamageMult = 1.0;        // the party's measured damage over its seeded projection
        double DamageWeight = 0.0;      // seconds of measurement behind DamageMult (the seed counts SEED_WEIGHT_SEC)
        double InflowPerHealth = 0.0;   // the tank's damage taken a second per unit of fighting creatures' maximum health
        double InflowWeight = 0.0;
        double Sustain = 0.0;           // the tank's healing received a second the party holds under pressure
        double SustainWeight = 0.0;
        double Scale = 1.0;             // the sustain scale: a wipe on a chosen gather shrinks it, a clean kill grows it
        uint32 Segments = 0;
    };

    struct Segment
    {
        bool Open = false;
        uint32 StartMs = 0;
        uint32 Samples = 0;
        uint32 Empty = 0;
        double Removed = 0.0;           // health the fighting creatures lost
        double CountSum = 0.0;
        double HealthSum = 0.0;         // Σ fighting creatures' maximum health, summed per sample
        double InflowSum = 0.0;
        double HealSum = 0.0;
        double TankPctSum = 0.0;
        float TankMinPct = 100.0f;
        bool TankDied = false;
        std::map<ObjectGuid, uint64> LastHealth;
    };

    struct Decision
    {
        bool Open = false;
        uint32 Chain = 0;
        uint32 Seq = 0;
        uint32 MadeMs = 0;
        uint32 FirstFightMs = 0;
        uint32 Chosen = 0;
        uint32 Ceiling = 0;
        double ProjKillSec = 0.0;
        double ProjSurvSec = 0.0;
        double ProjInflow = 0.0;        // the tank's projected incoming damage a second with every chosen creature alive
        double ProjDamage = 0.0;        // the party's projected damage a second at the chosen size
        std::set<ObjectGuid> Creatures;
        uint32 Samples = 0;
        double Removed = 0.0;
        double InflowSum = 0.0;
        double CountSum = 0.0;
        float TankMinPct = 100.0f;
    };

    struct Party
    {
        Model Fit;
        Segment Fight;
        Decision Open;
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

private:
    static void Sample(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    static void Learn(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now);
};

#endif // TRINITYCORE_BOT_GATHER_CAPACITY_H
