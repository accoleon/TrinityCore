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

void BotDungeonMgr::LoadNavLinks(bool reload)
{
    // Build into a fresh table and swap it in: one swap, no
    // window where the table is empty, so a `.bots navlinks reload` can never be
    // observed half-done by a crossing on the same world tick.
    std::map<uint32, std::vector<NavLink>> fresh;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_NAV_LINKS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* const fields = result->Fetch();

            NavLink link;
            link.Id = fields[0].GetUInt32();
            link.MapId = fields[1].GetUInt32();
            link.Ax = fields[2].GetFloat();
            link.Ay = fields[3].GetFloat();
            link.Az = fields[4].GetFloat();
            link.Bx = fields[5].GetFloat();
            link.By = fields[6].GetFloat();
            link.Bz = fields[7].GetFloat();
            link.Radius = fields[8].GetFloat();
            link.Bidirectional = fields[9].GetUInt8() != 0;
            link.Kind = fields[10].IsNull() ? std::string() : fields[10].GetString();
            // Kind `use` names the object to use (gameobject | creature) and, optionally, its gossip option.
            if (!fields[11].IsNull() && !fields[12].IsNull())
            {
                std::string const useType = fields[11].GetString();
                link.UseType = useType == "gameobject" ? 1 : useType == "creature" ? 2 : 0;
                link.UseEntry = fields[12].GetUInt32();
                link.HasGossip = !fields[13].IsNull() && !fields[14].IsNull();
                link.GossipMenu = fields[13].IsNull() ? 0 : fields[13].GetUInt32();
                link.GossipOption = fields[14].IsNull() ? 0 : fields[14].GetUInt32();
            }
            if (link.Kind == "use" && !link.UseType)
                continue;       // a use link that names nothing to use cannot be crossed

            // Map 0 (Eastern Kingdoms) is a map like any other; only a mouth without a radius is skipped.
            if (link.Radius <= 0.0f)
                continue;

            fresh[link.MapId].push_back(std::move(link));
        } while (result->NextRow());
    }

    uint32 count = 0;
    for (std::pair<uint32 const, std::vector<NavLink>> const& map : fresh)
        count += uint32(map.second.size());

    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _navLinks.swap(fresh);
    }

    {
        BotEvent ev("Debug", "startup", "navlinks");
        ev.Str("phase", reload ? "reload" : "startup").UInt("links", count).UInt("maps", _navLinks.size());
        ev.By(reload ? "gm" : "framework");
        ev.Emit();
    }
}

void BotDungeonMgr::LoadDungeonGates(bool reload)
{
    std::map<uint32, std::vector<DungeonGate>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_GATES)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const boss = fields[1].GetUInt32();
            std::string const type = fields[2].GetString();
            GateUse use;
            use.UseType = type == "gameobject" ? 1 : type == "creature" ? 2 : 0;
            use.Entry = fields[3].GetUInt32();
            use.HasGossip = !fields[4].IsNull() && !fields[5].IsNull();
            use.GossipMenu = fields[4].IsNull() ? 0 : fields[4].GetUInt32();
            use.GossipOption = fields[5].IsNull() ? 0 : fields[5].GetUInt32();
            if (!use.UseType || !use.Entry)
                continue;

            std::vector<DungeonGate>& gates = fresh[mapId];
            auto it = std::find_if(gates.begin(), gates.end(), [boss](DungeonGate const& g) { return g.BossEntry == boss; });
            if (it == gates.end())
            {
                DungeonGate gate;
                gate.MapId = mapId;
                gate.BossEntry = boss;
                gate.WsId = fields[6].GetUInt32();
                gate.WsValue = fields[7].GetInt32();
                gates.push_back(std::move(gate));
                it = gates.end() - 1;
            }
            it->Uses.push_back(use);
            ++rows;
        } while (result->NextRow());
    }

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
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _gates.swap(fresh);
        _boons.swap(freshBoons);
    }
    BotEvent("Debug", "startup", "dungeon_gates").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).UInt("boon_rows", boonRows).Emit();
    LoadPullChains(reload);
}

void BotDungeonMgr::LoadPullChains(bool reload)
{
    std::map<uint32, std::map<uint64, uint32>> freshOf;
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
            if (!chain || !spawn || !freshOf[mapId].emplace(spawn, chain).second)
                continue;
            fresh[mapId][chain].push_back(spawn);
            ++rows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _pullChainOf.swap(freshOf);
        _pullChains.swap(fresh);
    }
    BotEvent("Debug", "startup", "pull_chains").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
    LoadChainStands(reload);
    LoadRoutes(reload);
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
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _chainStands.swap(fresh);
    }
    BotEvent("Debug", "startup", "chain_stands").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
}

BotDungeonMgr::ChainStand BotDungeonMgr::ChainStandOf(uint32 mapId, uint32 chain) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (auto const of = _chainStands.find(mapId); of != _chainStands.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return ChainStand();
}

std::vector<uint64> BotDungeonMgr::PullChainSpawns(uint32 mapId, uint32 chain) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (auto const of = _pullChains.find(mapId); of != _pullChains.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return {};
}

std::vector<BotDungeonMgr::DungeonGate> BotDungeonMgr::CopyDungeonGates(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const it = _gates.find(mapId);
    return it == _gates.end() ? std::vector<DungeonGate>() : it->second;
}

std::vector<BotDungeonMgr::DungeonBoon> BotDungeonMgr::CopyDungeonBoons(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const it = _boons.find(mapId);
    return it == _boons.end() ? std::vector<DungeonBoon>() : it->second;
}

std::vector<uint32> BotDungeonMgr::GetGateMaps() const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::vector<uint32> maps;
    for (auto const& m : _gates)
        maps.push_back(m.first);
    return maps;
}

std::vector<BotDungeonMgr::NavLink> const& BotDungeonMgr::GetNavLinks(uint32 mapId) const
{
    static std::vector<NavLink> const empty;
    std::map<uint32, std::vector<NavLink>>::const_iterator const it = _navLinks.find(mapId);
    return it == _navLinks.end() ? empty : it->second;
}

std::vector<BotDungeonMgr::NavLink> BotDungeonMgr::CopyNavLinks(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::map<uint32, std::vector<NavLink>>::const_iterator const it = _navLinks.find(mapId);
    return it == _navLinks.end() ? std::vector<NavLink>() : it->second;
}

std::vector<uint32> BotDungeonMgr::GetNavLinkMaps() const
{
    std::vector<uint32> maps;
    maps.reserve(_navLinks.size());
    for (std::pair<uint32 const, std::vector<NavLink>> const& map : _navLinks)
        maps.push_back(map.first);
    return maps;
}
