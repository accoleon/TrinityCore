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

#include "BotGroupEvent.h"
#include "BotEventLog.h"
#include "DB2Stores.h"
#include "LFGMgr.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "Player.h"
#include <algorithm>

BotEvent& GroupJoinKey(BotEvent& ev, ObjectGuid const& group, uint32 instanceId)
{
    if (!sBotEventLog->Enabled())
        return ev;
    return ev.Instance(instanceId).Str("group", group.IsEmpty() ? std::string() : group.ToString()).UInt("instance_id", instanceId);
}

BotEvent& GroupInstanceBlock(BotEvent& ev, uint32 lfgDungeonId, ObjectGuid const& group, uint32 instanceId)
{
    if (!sBotEventLog->Enabled())
        return ev;

    lfg::LFGDungeonData const* data = lfgDungeonId ? sLFGMgr->GetLFGDungeonData(lfgDungeonId) : nullptr;
    LFGDungeonsEntry const* row = lfgDungeonId ? sLFGDungeonsStore.LookupEntry(lfgDungeonId) : nullptr;

    char const* type = "unknown";
    if (row && row->ScenarioID)
        type = "scenario";
    else if (data)
        type = data->raid ? "raid" : "dungeon";

    ev.UInt("lfg_dungeon", lfgDungeonId)
        .UInt("map", data ? data->map : (row ? uint32(std::max<int16>(0, row->MapID)) : 0))
        .UInt("difficulty", data ? uint32(data->difficulty) : (row ? uint32(std::max<int16>(0, row->DifficultyID)) : 0))
        .Str("instance_type", type)
        .UInt("group_size", data ? data->GroupSize() : (row ? uint32(row->CountTank) + row->CountHealer + row->CountDamage : 0));
    return GroupJoinKey(ev, group, instanceId);
}

uint32 GroupInstanceIdOf(Player const* bot, uint32 mapId)
{
    if (!bot || !bot->IsInWorld())
        return 0;
    Map const* map = bot->GetMap();
    if (!map || !map->Instanceable())
        return 0;
    if (mapId && map->GetId() != mapId)
        return 0;
    return map->GetInstanceId();
}

uint32 GroupLfgDungeonOfMap(uint32 mapId, uint32 difficulty)
{
    if (!mapId)
        return 0;
    for (LFGDungeonsEntry const* row : sLFGDungeonsStore)
        if (row->MapID >= 0 && uint32(row->MapID) == mapId && uint32(std::max<int16>(0, row->DifficultyID)) == difficulty
            && sLFGMgr->GetLFGDungeonData(row->ID))
            return row->ID;
    return 0;
}

uint32 GroupDungeonMapOf(uint32 lfgDungeonId)
{
    lfg::LFGDungeonData const* data = lfgDungeonId ? sLFGMgr->GetLFGDungeonData(lfgDungeonId) : nullptr;
    return data ? data->map : 0;
}
