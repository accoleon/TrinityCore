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
// Quest travel helpers more than one of the BotQuestMgr travel files uses.

#ifndef TRINITYCORE_BOT_QUEST_MGR_TRAVEL_SHARED_H
#define TRINITYCORE_BOT_QUEST_MGR_TRAVEL_SHARED_H

#include "BotQuestMgrInternal.h"
#include "Define.h"
#include <string>
#include <vector>

namespace BotQuestDetail
{
    /// The map each type 15 (MAP_OBJ_TRANSPORT) gameobject's passengers spawn on, inverted: spawn map ->
    /// the transport entries whose `Data6` (moTransport.SpawnMap) names it. Built once from the template store.
    std::unordered_map<uint32, std::vector<uint32>> const& TransportEntriesBySpawnMap();
}

#endif // TRINITYCORE_BOT_QUEST_MGR_TRAVEL_SHARED_H
