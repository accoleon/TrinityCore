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
#include "BotGateOrders.h"
#include "BotPassageOrders.h"
#include "StringConvert.h"
#include "Util.h"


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

void BotDungeonMgr::LoadRoutes(bool reload)
{
    std::vector<BotDungeonRoute::Row> rows;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_ROUTE_PULLS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            BotDungeonRoute::Row row;
            row.MapId = fields[0].GetUInt32();
            row.Difficulty = fields[1].GetUInt32();
            row.Pull = fields[2].GetUInt32();
            row.Ordinal = fields[3].GetUInt32();
            row.SpawnId = fields[4].GetUInt64();
            row.BossEntry = fields[5].GetUInt32();
            row.IntoBoss = fields[6].GetUInt32();
            row.KeyMin = fields[7].GetUInt32();
            row.KeyMax = fields[8].GetUInt32();
            row.Route = fields[9].GetUInt32();
            rows.push_back(row);
        } while (result->NextRow());
    }

    uint32 const read = uint32(rows.size());
    uint32 dropped = 0;
    BotDungeonRoute::Routes fresh = BotDungeonRoute::Build(std::move(rows), &dropped);
    uint32 const routes = uint32(fresh.size());
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
        _routes.swap(fresh);
    }
    BotEvent("Debug", "startup", "route_pulls").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", read).UInt("dropped", dropped).UInt("routes", routes).Emit();
}

void BotDungeonMgr::LoadCorridors(bool reload)
{
    std::vector<BotCorridorRules::Row> rows;
    std::vector<BotCorridorRules::AvoidRow> avoid;
    uint32 dropped = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_CORRIDOR)))
        do
        {
            Field* const fields = result->Fetch();
            BotCorridorRules::Row row;
            row.MapId = fields[0].GetUInt16();
            row.Route = fields[1].GetUInt32();
            row.Pull = fields[2].GetUInt32();
            bool const known = BotCorridorRules::KindOf(fields[3].GetStringView(), row.Is);
            row.Idx = fields[4].GetUInt32();
            row.X = fields[5].GetFloat();
            row.Y = fields[6].GetFloat();
            row.Z = fields[7].GetFloat();
            row.HalfWidth = fields[8].GetFloat();
            if (known)
                rows.push_back(row);
            else
                ++dropped;
        } while (result->NextRow());
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_AVOID)))
        do
        {
            Field* const fields = result->Fetch();
            avoid.push_back({ fields[0].GetUInt16(), fields[1].GetUInt32(), fields[2].GetUInt64(), fields[3].GetFloat() });
        } while (result->NextRow());

    uint32 const read = uint32(rows.size()), avoids = uint32(avoid.size());
    BotCorridorRules::Corridors fresh = BotCorridorRules::Build(std::move(rows), avoid);
    uint32 const corridors = uint32(fresh.size());
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
        _corridors.swap(fresh);
    }
    BotEvent("Debug", "startup", "route_corridors").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", read).UInt("dropped", dropped).UInt("avoid", avoids).UInt("corridors", corridors).Emit();
}

std::shared_ptr<BotCorridorRules::Corridor const> BotDungeonMgr::CorridorOf(uint32 mapId, uint32 route)
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    auto const it = _corridors.find({ mapId, route });
    return it == _corridors.end() ? nullptr : it->second;
}

std::vector<uint64> BotDungeonMgr::RoutePullSpawnsOfBoss(uint32 mapId, uint32 difficulty, uint32 route, uint32 bossEntry)
{
    std::vector<uint64> spawns;
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    auto const it = _routes.find({ mapId, difficulty, route });
    if (it == _routes.end() || !it->second)
        return spawns;
    for (BotDungeonRoute::Pull const& pull : it->second->Pulls)
        if (pull.BossEntry == bossEntry)
            spawns.insert(spawns.end(), pull.Spawns.begin(), pull.Spawns.end());
    return spawns;
}

std::shared_ptr<BotDungeonRoute::Route const> BotDungeonMgr::RouteOf(uint32 mapId, uint32 difficulty, uint32 route) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    auto const it = _routes.find({ mapId, difficulty, route });
    return it != _routes.end() ? it->second : nullptr;
}
