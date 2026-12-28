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

#ifndef TRINITYCORE_BOT_FORCES_ORDERS_H
#define TRINITYCORE_BOT_FORCES_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotForcesRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;

/// The enemy forces lane of the instance's order board: a keystone run ends only with its enemy forces at 100 percent, so the
/// lane keeps what the run has and what its planned pulls still give at the need.
///
/// Reading (once a second, `Read`): the scenario's progress bar (`InstanceScenario::GetProgressBar`) for what the run has, what it
/// needs and each creature's value; the living creatures of the run's route, without those the puller gave up on or left more
/// than its search range behind; the guide's bosses not killed yet.
///
/// Short: the packs off the plan (alive, hostile, linked as a pull links them) that cover the missing forces for the least time
/// (`BotForcesRules::Cover`). A pack costs the walk to it from the party's place or from a place the party still goes to, before
/// that place's own fight, its own projected fight or what it adds to a route pull's (`BotGatherCapacity::FitsBeside`), and the
/// healing its damage takes longer than the fight (`BotGatherCapacity::PullCost`). It never comes before its own part of the
/// route nor after the last boss while one is left. A pack a passage (`BotPassageOrders`) leads past is one of them: ahead, the passage is
/// given up for it; behind, the party goes back once no creature waits to be carried into a boss. A pack chosen becomes a pull of the run's route (`BotDungeonRoute::Compose`), so the pickers,
/// the gathers, the overlap and the lust plan take it as any other; its order stays on the board until it is dead.
///
/// Too much, with `Bot.Dungeon.ForcesLeaveOut`: a pack of the route not started yet is left standing when the rest still reaches the need with
/// `BotForcesRules::RESERVE` to spare and nothing else needs it dead: it stands `KEEP_YD` clear of the walks between the other places, `STAND_YD` of every gather's stand and of the
/// spawns of the gates and boons, walks no path, is linked to nothing that is pulled, and is no boss, lust or carried pull and no pull a passage
/// (`BotPassageOrders`) comes before.
///
/// Rows: `Group.forces.reading` (each change of what the run will have at its end, with the creatures given up), `Group.forces.plan`
/// (the packs chosen with place and seconds, and why each other pack was refused).
class TC_GAME_API BotForcesOrders
{
public:
    using Run = BotDungeonMgr::Run;

    /// The longest walk to a pack the lane adds; the route pick looks this far for one.
    static constexpr float ADDED_RANGE_YD = 350.0f;

    /// A pack the lane added to the route.
    struct Fetch
    {
        uint32 Number = 0;              // its pull in the run's route
        uint32 Into = 0;                // the route pull it is fought with (0: a pull of its own)
        uint32 Before = 0;              // the route pull it comes before (0: the last one before `Boss`)
        uint32 Boss = 0;
        uint32 Forces = 0;
        uint64 OrderId = 0;
        bool OfWay = false;             // it stands on the only way to a pull (`TakeWay`): fought whatever its forces, without an order
        std::vector<uint64> Spawns;
        std::vector<uint32> Packs;      // of the way: per spawn the pack it stands in
    };

    enum class WayTake : uint8 { Taken, Planned, Refused };

    /// A walk between two places: its yards (`BotForcesRules::NO_WAY`: none) and its points.
    struct Walk
    {
        double Yd = BotForcesRules::NO_WAY;
        std::vector<std::pair<float, float>> Points;
    };
    struct Spot
    {
        uint64 Key = 0;                 // a spawn id, or a guide step's order from `GUIDE_KEY` on
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    struct Party
    {
        BotForcesRules::Reading Last;
        bool Read = false;
        std::unordered_map<uint32, uint32> Values;      // creature entry -> forces
        uint32 OffMs = 0;               // since when the run is short, or has too much (0: neither)
        uint32 PlannedMs = 0;           // the last plan
        uint32 NextNumber = 0;
        std::vector<Fetch> Fetches;
        std::unordered_set<uint64> LeftOut;
        std::string Refused;            // the refusals of the last plan row
        bool NothingLeft = false;       // the last plan found no pack for what is missing, and the route has no place left
        bool WentOn = false;            // the run goes on after its last boss (`GoesOn`)
        // The walks between the route's pulls, the guide's points and the packs, measured a few a tick.
        std::vector<Spot> Spots;
        std::map<std::pair<std::size_t, std::size_t>, Walk> Walks;
        std::vector<std::pair<std::size_t, std::size_t>> ToMeasure;
        std::size_t WalksKilled = 0;    // the bosses dead when they were measured: a door may have opened since
        std::size_t WalksSpots = 0;
    };

    struct State
    {
        uint32 LastPlanMs = 0;
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner State - by group, dropped when its run ends
    };

    /// The run's enemy forces as last read, null when it has none.
    static BotForcesRules::Reading const* ReadingOf(BotInstanceController& controller, ObjectGuid group);
    /// The packs of a way pull nobody has touched leave it once another of its packs fights or is dead (`BotForcesRules::WayRest`):
    /// the run's route, its pack and the gather's legs not walked yet lose them.
    static void DropWayRest(BotInstanceController& controller, BotDungeonMgr::Run& run, Player* tank);
    /// \a blockers and the creatures each calls when it is pulled (those within the assistance radius, its formation) in \a pack, without
    /// \a target. False when one of them cannot be pulled (\a why).
    static bool PackOfWay(BotInstanceController& controller, Run& run, Player* tank, std::vector<Creature*> const& blockers, Creature const* target,
        std::vector<Creature*>& pack, char const*& why);
    /// Makes \a blockers, creatures no way to \a target leads round, with the packs they call, a pull of the run's route before
    /// \a target's. `Planned`: one of them is already such a pull. `Refused`: one of them cannot be pulled (\a why), or the run has no
    /// route. \a taken: how many creatures the pull has; \a fits: the party lives through it alone (`BotGatherCapacity::FitsBeside`).
    /// With \a judge only nothing changes.
    static WayTake TakeWay(BotInstanceController& controller, Run& run, Player* tank, std::vector<Creature*> const& blockers, Creature* target,
        bool judge, uint32& taken, bool& fits, char const*& why);
    /// Whether a keystone run whose bosses are dead goes on: enemy forces are missing, its timer runs, and the route's living creatures or
    /// a pack the lane can still add give them.
    static bool GoesOn(BotInstanceController& controller, Run const& run, Player* bot);
    /// The controller's tick, once a second.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

private:
    struct Survey;

    static Party& PartyFor(BotInstanceController& controller, Run& run);
    static void PlanRun(BotInstanceController& controller, InstanceMap* map, Run& run, Player* tank, uint32 now);
    static Survey Look(BotInstanceController& controller, Party& party, Run& run, Player* tank, InstanceMap* map);
    static void CloseOrders(BotInstanceController& controller, Party& party, Run& run, InstanceMap* map, Survey const& survey, uint32 now);
    static void Apply(Party const& party, Run& run);
    static bool Measure(Party& party, Survey const& survey, Run& run, Player* tank);
    static void Add(BotInstanceController& controller, Party& party, Survey const& survey, Run& run, Player* tank, uint32 now);
    static void Leave(BotInstanceController& controller, Party& party, Survey const& survey, Run& run, Player* tank, uint32 now);
};

// The state under a name a header declares without this one.
struct BotForcesState : BotForcesOrders::State { };

#endif // TRINITYCORE_BOT_FORCES_ORDERS_H
