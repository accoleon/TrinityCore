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


#ifndef TRINITYCORE_BOT_WALK_IN_ORDERS_H
#define TRINITYCORE_BOT_WALK_IN_ORDERS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <cstddef>
#include <string>

class Player;

/// The walk-in of a party sent to a dungeon the way players go there, with no finder: the leader sets the difficulty and
/// the members travel to the map's entrance and walk in.
class TC_GAME_API BotWalkInOrders
{
public:
    /// A party sent to a dungeon the way players go there, with no finder: the leader \a leader sets the group's
    /// difficulty through the client's own handler (CMSG_SET_DUNGEON_DIFFICULTY / CMSG_SET_RAID_DIFFICULTY), the group
    /// is registered as a staged run on \a instanceMap with travel (`BotLfgMgr::RegisterStagedGroup`), and each member
    /// then travels to the map's entrance and walks in (`UpdateWalkIn`). False with \a reply naming why when the
    /// leader leads no group, the group is a finder group, the router knows no entrance into the map or the handler
    /// left another difficulty. World thread only.
    static bool StartWalkIn(Player* leader, uint32 instanceMap, uint8 difficulty, std::string& reply);

    /// The walk-in of a member of a `travel` group not yet on its instance map: the routed trip to the entrance
    /// (`BotQuestMgr::TravelToMap`), held within WALKIN_GATHER_YD of the entrance until every living member stands
    /// there too or is inside (at most WALKIN_GATHER_MAX_MS). True when it owns the bot's tick.
    static bool UpdateWalkIn(Player* bot);

    /// Forget \a guid's walk-in record (the bot logged out).
    static void StopBot(ObjectGuid guid);
    /// 1 while \a guid holds a walk-in record, else 0.
    static std::size_t CountBotState(ObjectGuid guid);
};

#endif // TRINITYCORE_BOT_WALK_IN_ORDERS_H
