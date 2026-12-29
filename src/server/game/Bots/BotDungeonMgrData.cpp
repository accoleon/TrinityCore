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

#include "BotDungeonMgrInternal.h"


std::vector<BotDungeonMgr::EventSummonedBoss> const& BotDungeonMgr::EventSummoned(uint32 mapId) const
{
    static std::vector<EventSummonedBoss> const none;

    std::map<uint32, std::vector<EventSummonedBoss>>::const_iterator const it = _eventSummoned.find(mapId);
    return it == _eventSummoned.end() ? none : it->second;
}

std::string BotDungeonMgr::EventSummonedText(uint32 mapId) const
{
    std::vector<EventSummonedBoss> const& rows = EventSummoned(mapId);
    if (rows.empty())
        return "no row for this map: every boss its instance script knows has a static spawn";

    std::string text;
    for (EventSummonedBoss const& row : rows)
    {
        if (!text.empty())
            text += "; ";
        text += Trinity::StringFormat("{} ({})", row.Entry, row.Source);
    }

    return text;
}

void BotDungeonMgr::LoadEventSummoned()
{
    _eventSummoned.clear();

    QueryResult result = WorldDatabase.Query("SELECT map, entry, source_script FROM instance_event_summoned");
    if (!result)
    {
        BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", 0).UInt("maps", 0).Emit();
        return;
    }

    uint32 rows = 0;
    do
    {
        Field* const fields = result->Fetch();
        uint32 const mapId = fields[0].GetUInt32();
        uint32 const entry = fields[1].GetUInt32();
        std::string const source = fields[2].IsNull() ? std::string() : fields[2].GetString();
        if (!mapId || !entry)
            continue;

        _eventSummoned[mapId].push_back(EventSummonedBoss{ entry, source });
        ++rows;
    } while (result->NextRow());

    BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", rows).UInt("maps", _eventSummoned.size()).Emit();

    for (std::pair<uint32 const, std::vector<EventSummonedBoss>> const& map : _eventSummoned)
        BotEvent("Debug", "startup", "event_summoned_map").By("framework").UInt("map", map.first).UInt("bosses", map.second.size())
            .Str("text", EventSummonedText(map.first)).Emit();
}
