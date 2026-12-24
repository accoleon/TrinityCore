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

#ifndef TRINITYCORE_BOT_ROUTE_VIEW_H
#define TRINITYCORE_BOT_ROUTE_VIEW_H

#include "BotCorridorRules.h"
#include "BotDungeonMgr.h"
#include "Define.h"
#include <vector>

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;

/// The controller's one view of a run's route (`Run::RouteView`): the corridor the tank walks from pull to pull, the creatures that stand
/// along it with their place in the route, and the distance kept from them. The lanes that lead the tank read it.
class TC_GAME_API BotRouteView
{
public:
    using State = BotDungeonMgr::Run::RouteViewState;

    /// The living creatures of the instance, read again where the view is older than half a second.
    static std::vector<State::Stander> const& Standers(Player* asks, BotDungeonMgr::Run& run);
    /// The living creature of \a stander, null when it is gone.
    static Creature* CreatureOf(Player* asks, State::Stander const& stander);
    /// The corridor of the run's route, null when its tables have none.
    static BotCorridorRules::Corridor const* CorridorOf(BotDungeonMgr::Run& run);
    /// The stretches a walk to route pull \a pull may use: from the pull before the run's last one, or before \a pull, up to it. \a pull 0:
    /// up to the pull after the run's last one.
    static std::vector<BotCorridorRules::Stretch> StretchesTo(BotDungeonMgr::Run& run, uint32 pull);
    /// Every stretch the party has come along, up to the pull after the run's last one.
    static std::vector<BotCorridorRules::Stretch> StretchesCome(BotDungeonMgr::Run& run);
    /// The ledges the corridor leads over, up to the pull after the next one (`BotLedgeRules::Find`): where the logged players jumped down to a floor
    /// the navmesh does not join, or joins by a far longer walk. Each pull's stretches are read once, when their part of the navmesh is loaded.
    static std::vector<BotPullApproach::Drop> const& Drops(Player* asks, BotDungeonMgr::Run& run);
    /// Whether the corridor's table names the yards the logs keep from \a spawn: they leave it alone.
    static bool LeftAlone(BotDungeonMgr::Run& run, uint64 spawn);
    /// Sends \a bot off the edge of \a drop to its landing, and its summons beside it too. False where it cannot jump now.
    static bool Jump(Player* bot, BotDungeonMgr::Run const& run, BotPullApproach::Drop const& drop, char const* walk);
    /// Notes where each run's tank stands and writes one row when it leaves the corridor, with the reason, and one when it is back.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
};

#endif // TRINITYCORE_BOT_ROUTE_VIEW_H
