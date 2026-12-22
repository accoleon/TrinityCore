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

#ifndef TRINITYCORE_BOT_PACE_ORDERS_H
#define TRINITYCORE_BOT_PACE_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"

class BotInstanceController;
class InstanceMap;

/// The pace lane of the instance controller: a keystone run's walks between pulls. While nobody fights and the tank walks, each
/// member spends the movement abilities its spec's rows of `characters.bot_walk_pace` name, when `BotPaceRules::Decide` says that
/// the walk is worth it and the next fight does not miss it: the tank ahead while its party keeps up, the others behind it. A
/// dash or leap whose way or landing comes within a waiting creature's aggro radius is not made. The gather's walk stays the
/// tank's own (`BotAI::UseGatherWalkAbility`).
class TC_GAME_API BotPaceOrders
{
public:
    /// The controller's tick.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// Read `characters.bot_walk_pace` (boot).
    static void Load();
};

#endif // TRINITYCORE_BOT_PACE_ORDERS_H
