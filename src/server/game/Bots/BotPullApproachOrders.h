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
#include "Define.h"
#include "ObjectGuid.h"
#include <vector>

class Creature;
class Player;

/// The controller's pull planning on a run with a pull route (`bot_dungeon_route_pull`): what a pull may wake besides its
/// pack. The puller's approach to the pack a pull opens on keeps out of the aggro radius of every creature the pull does
/// not take - a spawn off the route, a route spawn outside the committed pack (`BotPullApproach`): the puller walks round
/// it by waypoints, and opens on the pack from the last one. A guide boon waits while a route creature stands by its spawn
/// or on the straight walk to it: the route pulls it first, in route order (`BotBoonOrders`).
class TC_GAME_API BotPullApproachOrders
{
public:
    /// The pull of \a run just committed to its pack with \a head: plans the puller's approach. True when a way round is
    /// set (the puller walks it before it opens on the pack, `Step`); false when the straight approach is clear, the run has
    /// no route, or no way round exists (named in the `Group.pull.approach` row).
    /// \a pack is the pack the pull commits to. A chained pull's gather (`BotDungeonMgr::ChainBegin`) waits for the way
    /// round's end and starts from there.
    static bool Begin(Player* tank, BotDungeonMgr::Run& run, Creature* head, std::vector<ObjectGuid> const& pack);
    /// The puller's tick while a way round is set: walks to the next waypoint. True while the walk owns the puller; false
    /// once it ends (the last waypoint reached, the pack or the puller in combat, the head gone, or its bound spent).
    static bool Step(Player* tank, BotDungeonMgr::Run& run, uint32 now, bool movementOverridden);
    /// Drops a way round in progress (a new pull, a wipe).
    static void Clear(BotDungeonMgr::Run& run);
    /// The route creature not fighting the party that stands, within its aggro radius plus margin (at least the walk
    /// clear's range), by the point
    /// (\a x, \a y, \a z) or on the straight walk of \a puller to it; null when none.
    static Creature* RouteGuard(Player* puller, BotDungeonMgr::Run& run, float x, float y, float z);
};

#endif // TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H
