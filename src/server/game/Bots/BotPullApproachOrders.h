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

#ifndef TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H
#define TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;

/// The pull-walk lane of the instance's order board: the controller plans how the puller reaches the pull it committed to.
/// The commit asks for the plan (`Ask`) and the puller holds until it is made. The plan is a list of legs: one to the head
/// (the puller opens the pull there), or on a chained pull (`bot_dungeon_pull_chain`) one per creature the gather draws,
/// in the gather's order (`BotPullApproach::GatherOrder`: route pull by route pull, nearest first). On a run with a pull
/// route each leg's walk keeps out of the aggro radius of every creature the pull does not take (a spawn off the route, a
/// route spawn outside the pull, a patrol where it stands and where it walks to next) by rim waypoints
/// (`BotPullApproach::Plans`, each leg checked on the navmesh). The controller issues the current leg to the puller as a
/// pull-walk order (`BotOrder::PullWalkFields`), checks its way while it is walked (a patrol moves) and plans it again
/// from where the puller stands when something stands on it; a leg with no way round holds the puller until one opens or
/// the leg's bound is spent. A guide boon waits while a route creature stands by its spawn or on the straight walk to it:
/// the route pulls it first, in route order (`BotBoonOrders`, `RouteGuard`).
class TC_GAME_API BotPullApproachOrders
{
public:
    /// The puller's commit of a pull opening on \a head (not an engaged pick, not a ranged pull): asks the controller for
    /// the walk plan. \a chainAllowed: no member is fighting, so a chained pull may be gathered.
    static void Ask(BotDungeonMgr::Run& run, Creature* head, bool chainAllowed, uint32 now);
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// The puller's tick while the run has a walk plan: holds while the plan is asked, then carries out its open
    /// pull-walk order. True while the plan owns the puller's movement.
    static bool Execute(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 now, bool movementOverridden);
    /// The route creature not fighting the party that stands, within its aggro radius plus margin (at least the walk
    /// clear's range), by the point (\a x, \a y, \a z) or on the straight walk of \a puller to it; null when none.
    /// The spells \a bot's rotation leaves to the stand opener now: while a chained gather with a guide stand runs, its spec's
    /// held `STAND_OPENER` spells; from the stand, its opener steps not cast yet. Empty below `STAND_OPENER_RELEASE_HP_PCT`.
    static void StandOpenerHeld(Player* bot, std::vector<uint32>& out);
    static Creature* RouteGuard(Player* puller, BotDungeonMgr::Run& run, float x, float y, float z);

private:
    static uint32 FindChain(Player* tank, BotDungeonMgr::Run const& run, std::vector<uint64>& spawns);
    static void MakePlan(Player* tank, BotDungeonMgr::Run& run, uint32 now);
    static void Advance(BotOrder::Board& board, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    static void Collapse(BotOrder::Board& board, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    /// The stand opener, planned at the stand's start: each living member's casts of `STAND_OPENER` its spec knows, at the
    /// row's offset from the stand (the reference party's casts at its first stand), into `Run::Chain.Opener`.
    static void PlanStandOpener(Player* tank, BotDungeonMgr::Run& run, uint32 standMs);
    static void EndPlan(BotOrder::Board& board, Player* tank, BotDungeonMgr::Run& run, uint32 now, char const* why,
        BotOrder::OrderState state, BotOrder::Reason reason, char const* chainReason);
};

#endif // TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H
