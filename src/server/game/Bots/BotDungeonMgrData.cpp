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

void BotDungeonMgr::LoadEntryQuests()
{
    _entryQuests.clear();

    uint32 rows = 0;
    if (QueryResult result = WorldDatabase.Query("SELECT map_id, quest_id, giver_entry FROM bot_instance_entry_quest ORDER BY map_id, quest_id"))
    {
        do
        {
            Field* const fields = result->Fetch();
            EntryQuest row;
            uint32 const mapId = fields[0].GetUInt32();
            row.QuestId = fields[1].GetUInt32();
            row.GiverEntry = fields[2].GetUInt32();
            if (!row.QuestId || !row.GiverEntry)
                continue;
            _entryQuests[mapId].push_back(row);
            ++rows;
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "entry_quests").By("framework").UInt("rows", rows).UInt("maps", _entryQuests.size()).Emit();
}

uint32 BotDungeonMgr::TakeEntryQuestsAtEntrance(Player* member, std::string& missed) const
{
    uint32 rewarded = 0;
    auto const miss = [&](std::string const& text) { missed += (missed.empty() ? "" : ", ") + text; };
    if (!member || !member->IsInWorld())
        return rewarded;

    std::map<uint32, std::vector<EntryQuest>>::const_iterator const rows = _entryQuests.find(member->GetMapId());
    if (rows == _entryQuests.end())
        return rewarded;

    for (EntryQuest const& row : rows->second)
    {
        if (member->IsQuestRewarded(row.QuestId))
            continue;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        if (!quest)
        {
            miss(Trinity::StringFormat("{} no quest template", row.QuestId));
            continue;
        }
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
        {
            miss(Trinity::StringFormat("{} no giver {} within {:.0f} yd", row.QuestId, row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS));
            continue;
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_NONE)
        {
            if (!member->CanTakeQuest(quest, false) || !member->CanAddQuest(quest, false))
            {
                miss(Trinity::StringFormat("{} cannot be taken", row.QuestId));
                continue;
            }
            member->AddQuestAndCheckCompletion(quest, giver);
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_COMPLETE && member->CanRewardQuest(quest, false))
            member->RewardQuest(quest, LootItemType::Item, 0, giver, false);
        if (member->IsQuestRewarded(row.QuestId))
            ++rewarded;
        else
            miss(Trinity::StringFormat("{} status {}", row.QuestId, uint32(member->GetQuestStatus(row.QuestId))));
    }
    return rewarded;
}

void BotDungeonMgr::LoadDungeonBoons(bool reload)
{
    uint32 const rows = BotGateOrders::LoadTable();
    uint32 const passages = BotPassageOrders::LoadTable();

    std::map<uint32, std::vector<DungeonBoon>> freshBoons;
    uint32 boonRows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_BOONS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            DungeonBoon boon;
            boon.MapId = fields[0].GetUInt32();
            boon.BossEntry = fields[1].GetUInt32();
            std::string const type = fields[2].GetString();
            boon.UseType = type == "gameobject" ? 1 : type == "creature" ? 2 : 0;
            boon.Entry = fields[3].GetUInt32();
            boon.Aura = fields[4].GetUInt32();
            boon.RefreshS = fields[5].GetUInt32();
            boon.FormSpell = fields[6].GetUInt32();
            if (!boon.UseType || !boon.Entry || !boon.Aura)
                continue;
            freshBoons[boon.MapId].push_back(boon);
            ++boonRows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
        _boons.swap(freshBoons);
    }
    BotEvent("Debug", "startup", "dungeon_gates").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).UInt("boon_rows", boonRows).UInt("passages", passages).Emit();
    LoadPullChains(reload);
}

void BotDungeonMgr::LoadPullChains(bool reload)
{
    std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>> freshOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PULL_CHAINS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const chain = fields[1].GetUInt32();
            uint64 const spawn = fields[2].GetUInt64();
            uint32 const route = fields[3].GetUInt32();
            if (!chain || !spawn || !freshOf[{ mapId, route }].emplace(spawn, chain).second)
                continue;
            fresh[mapId][chain].push_back(spawn);
            ++rows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
        _pullChainOf.swap(freshOf);
        _pullChains.swap(fresh);
    }
    BotEvent("Debug", "startup", "pull_chains").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
    LoadChainStands(reload);
    LoadRoutes(reload);
    LoadCorridors(reload);
}

void BotDungeonMgr::LoadChainStands(bool reload)
{
    std::map<uint32, std::map<uint32, ChainStand>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_CHAIN_STANDS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const chain = fields[1].GetUInt32();
            uint8 const kind = fields[2].GetUInt8();
            if (!chain || (kind != uint8(ChainStandKind::Party) && kind != uint8(ChainStandKind::Tank)))
                continue;
            ChainStand stand;
            stand.Kind = ChainStandKind(kind);
            stand.Pos.Relocate(fields[3].GetFloat(), fields[4].GetFloat(), fields[5].GetFloat());
            for (std::string_view token : Trinity::Tokenize(fields[6].GetStringView(), ',', false))
                if (Optional<uint64> const spawn = Trinity::StringTo<uint64>(token); spawn && *spawn)
                    stand.Tags.push_back(*spawn);
            fresh[mapId][chain] = std::move(stand);
            ++rows;
        } while (result->NextRow());
    }
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
        _chainStands.swap(fresh);
    }
    BotEvent("Debug", "startup", "chain_stands").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
}

BotDungeonMgr::ChainStand BotDungeonMgr::ChainStandOf(uint32 mapId, uint32 chain) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    if (auto const of = _chainStands.find(mapId); of != _chainStands.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return ChainStand();
}

std::vector<uint64> BotDungeonMgr::PullChainSpawns(uint32 mapId, uint32 chain) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    if (auto const of = _pullChains.find(mapId); of != _pullChains.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return {};
}

uint32 BotDungeonMgr::PullChainOf(uint32 mapId, uint32 route, uint64 spawnId) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    if (auto const of = _pullChainOf.find({ mapId, route }); of != _pullChainOf.end())
        if (auto const it = of->second.find(spawnId); it != of->second.end())
            return it->second;
    return 0;
}

std::vector<BotDungeonMgr::DungeonBoon> BotDungeonMgr::CopyDungeonBoons(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_guideTablesMutex);
    auto const it = _boons.find(mapId);
    return it == _boons.end() ? std::vector<DungeonBoon>() : it->second;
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
