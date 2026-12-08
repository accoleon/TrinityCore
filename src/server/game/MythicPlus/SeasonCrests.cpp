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

#include "SeasonCrests.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MythicPlusMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Timer.h"
#include "WeeklyRewards.h"
#include <algorithm>

namespace
{
char const* GetSourceName(SeasonCrestSource source)
{
    switch (source)
    {
        case SeasonCrestSource::Dungeon:    return "dungeon";
        case SeasonCrestSource::MythicPlus: return "mythicplus";
        case SeasonCrestSource::Raid:       return "raid";
        case SeasonCrestSource::Delve:      return "delve";
    }
    return "unknown";
}

char const* GetValueName(SeasonCrestSource source)
{
    switch (source)
    {
        case SeasonCrestSource::Dungeon:
        case SeasonCrestSource::Raid:       return "difficulty";
        case SeasonCrestSource::MythicPlus: return "level";
        case SeasonCrestSource::Delve:      return "tier";
    }
    return "value";
}
}

SeasonCrestMgr* SeasonCrestMgr::instance()
{
    static SeasonCrestMgr instance;
    return &instance;
}

void SeasonCrestMgr::LoadFromDB()
{
    uint32 oldMSTime = getMSTime();
    for (std::vector<Reward>& rewards : _rewards)
        rewards.clear();

    uint32 count = 0;
    //                                               0       1         2         3           4
    if (QueryResult result = WorldDatabase.Query("SELECT Source, RangeMin, RangeMax, CurrencyID, Amount FROM season_crest_reward ORDER BY Source, RangeMin"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint8 source = fields[0].GetUInt8();
            Reward reward{ fields[1].GetUInt32(), fields[2].GetUInt32(), fields[3].GetUInt32(), fields[4].GetUInt32() };
            if (source < uint8(SeasonCrestSource::Dungeon) || source > uint8(SeasonCrestSource::Delve))
            {
                TC_LOG_ERROR("sql.sql", "Table `season_crest_reward` has unknown Source {}, skipped", source);
                continue;
            }

            if (!sCurrencyTypesStore.LookupEntry(reward.CurrencyID))
            {
                TC_LOG_ERROR("sql.sql", "Table `season_crest_reward` (Source {}, MinValue {}) has CurrencyID {} missing from CurrencyTypes, skipped", source, reward.MinValue, reward.CurrencyID);
                continue;
            }

            if (reward.MinValue > reward.MaxValue || !reward.Amount)
            {
                TC_LOG_ERROR("sql.sql", "Table `season_crest_reward` (Source {}, MinValue {}) has an empty range or a zero Amount, skipped", source, reward.MinValue);
                continue;
            }

            _rewards[source].push_back(reward);
            ++count;
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} season crest rewards in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
}

SeasonCrestMgr::Reward const* SeasonCrestMgr::FindReward(SeasonCrestSource source, uint32 value) const
{
    for (Reward const& reward : _rewards[uint8(source)])
        if (value >= reward.MinValue && value <= reward.MaxValue)
            return &reward;

    return nullptr;
}

void SeasonCrestMgr::Award(Player* player, SeasonCrestSource source, uint32 value, uint32 mapId, CurrencyGainSource gainSource) const
{
    Reward const* reward = FindReward(source, value);
    if (!reward)
        return;

    player->AddCurrency(reward->CurrencyID, reward->Amount, gainSource);
    TC_LOG_INFO("server.seasoncrests", "SeasonCrests: {} +{} currency {} from {} (map {}, {} {})",
        player->GetName(), reward->Amount, reward->CurrencyID, GetSourceName(source), mapId, GetValueName(source), value);
}

bool SeasonCrestMgr::OnDungeonEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter, bool allBossesDone)
{
    Difficulty difficulty = map->GetDifficultyID();
    if (difficulty != DIFFICULTY_HEROIC && difficulty != DIFFICULTY_MYTHIC)
        return false;

    MapEntry const* mapEntry = map->GetEntry();
    if (!mapEntry || mapEntry->InstanceType != MAP_INSTANCE)
        return false;

    std::vector<int32> const& seasonMaps = sMythicPlusMgr->GetSeasonMaps();
    bool seasonMap = std::ranges::any_of(seasonMaps, [&](int32 mapChallengeModeId)
    {
        MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
        return challengeMode && uint32(challengeMode->MapID) == map->GetId();
    });
    if (!seasonMap)
        return false;

    uint32 finalEncounter = sWeeklyRewardMgr->GetFinalDungeonEncounter(map->GetId());
    if (!allBossesDone && (!finalEncounter || dungeonEncounter->ID != finalEncounter))
        return false;

    map->DoOnPlayers([&](Player* player)
    {
        if (!player->IsLockedToDungeonEncounter(dungeonEncounter->ID))
            Award(player, SeasonCrestSource::Dungeon, uint32(difficulty), map->GetId(), CurrencyGainSource::Loot);
    });
    return true;
}

void SeasonCrestMgr::OnRaidEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter)
{
    if (!sWeeklyRewardMgr->IsSeasonRaid(map->GetId()))
        return;

    uint32 difficulty = uint32(map->GetDifficultyID());
    map->DoOnPlayers([&](Player* player)
    {
        if (!player->IsLockedToDungeonEncounter(dungeonEncounter->ID))
            Award(player, SeasonCrestSource::Raid, difficulty, map->GetId(), CurrencyGainSource::Loot);
    });
}

void SeasonCrestMgr::OnKeystoneCompleted(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level)
{
    if (!sMythicPlusMgr->IsSeasonMap(challengeMode->ID))
        return;

    Award(player, SeasonCrestSource::MythicPlus, level, uint32(challengeMode->MapID), CurrencyGainSource::Script);
}

void SeasonCrestMgr::OnDelveCompleted(InstanceMap* map, uint32 tier)
{
    map->DoOnPlayers([&](Player* player)
    {
        Award(player, SeasonCrestSource::Delve, tier, map->GetId(), CurrencyGainSource::Script);
    });
}
