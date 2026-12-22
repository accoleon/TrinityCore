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

#ifndef TRINITYCORE_BOT_FLOOR_ORDERS_H
#define TRINITYCORE_BOT_FLOOR_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"

class Player;

/// The floor lane of the instance controller: every living member of a run, the tank too, that stands on ground with no way
/// off - a closed part of the navmesh (a ledge, a rock) or off it - goes back to the last point of the open floor it stood on
/// (`BotFloorRules::LeaveHow`): a jump down when a player's jump carries there, else a teleport. The member's own walks cannot
/// take it off, and the follow's teleport brings a follower to the tank, never the tank off the ledge.
class TC_GAME_API BotFloorOrders
{
public:
    /// \a bot's tick (`BotDungeonMgr::UpdateBot`, the controller held, \a bot alive and not crossing a nav link). True while the
    /// lane owns the bot's movement (its jump).
    static bool Execute(Player* bot, BotDungeonMgr::Run& run, uint32 now);
};

#endif // TRINITYCORE_BOT_FLOOR_ORDERS_H
