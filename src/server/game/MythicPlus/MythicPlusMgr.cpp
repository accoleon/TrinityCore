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

#include "MythicPlusMgr.h"
#include "CharacterDatabase.h"
#include "Common.h"
#include "Config.h"
#include "Containers.h"
#include "GameObjectData.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "ItemDefines.h"
#include "Log.h"
#include "Mail.h"
#include "MapUtils.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QueryCallback.h"
#include "Random.h"
#include "Timer.h"
#include "Transaction.h"
#include "WeeklyRewards.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <fmt/ranges.h>

namespace
{
constexpr int32 KEYSTONE_AFFIX_TYRANNICAL = 9;
constexpr int32 KEYSTONE_AFFIX_FORTIFIED  = 10;

template <typename T>
std::vector<T> ParseList(std::string const& text)
{
    std::vector<T> values;
    for (std::string_view token : Trinity::Tokenize(text, ' ', false))
        if (Optional<T> value = Trinity::StringTo<T>(token))
            values.push_back(*value);
    return values;
}
}

MythicPlusMgr* MythicPlusMgr::instance()
{
    static MythicPlusMgr instance;
    return &instance;
}

void MythicPlusMgr::LoadEndChests()
{
    uint32 oldMSTime = getMSTime();
    _endChests.clear();

    //                                               0                   1             2          3          4          5
    if (QueryResult result = WorldDatabase.Query("SELECT MapChallengeModeID, GameObjectID, PositionX, PositionY, PositionZ, Orientation FROM mythic_plus_end_chest"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 mapChallengeModeId = fields[0].GetUInt32();
            MythicPlusEndChest chest;
            chest.GameObjectId = fields[1].GetUInt32();
            if (!fields[2].IsNull() && !fields[3].IsNull() && !fields[4].IsNull() && !fields[5].IsNull())
                chest.Pos.emplace(fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat(), fields[5].GetFloat());

            if (!sMapChallengeModeStore.LookupEntry(mapChallengeModeId))
            {
                TC_LOG_ERROR("sql.sql", "Table `mythic_plus_end_chest` has MapChallengeModeID {} missing from MapChallengeMode, skipped", mapChallengeModeId);
                continue;
            }

            GameObjectTemplate const* chestTemplate = sObjectMgr->GetGameObjectTemplate(chest.GameObjectId);
            if (!chestTemplate || chestTemplate->type != GAMEOBJECT_TYPE_CHEST || !chestTemplate->chest.DungeonEncounter)
            {
                TC_LOG_ERROR("sql.sql", "Table `mythic_plus_end_chest` (MapChallengeModeID {}) has GameObjectID {} that is not a chest of a dungeon encounter, skipped",
                    mapChallengeModeId, chest.GameObjectId);
                continue;
            }

            _endChests.emplace(mapChallengeModeId, chest);
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} Mythic+ end chests in {} ms", _endChests.size(), GetMSTimeDiffToNow(oldMSTime));
}

MythicPlusEndChest const* MythicPlusMgr::GetEndChest(uint32 mapChallengeModeId) const
{
    return Trinity::Containers::MapGetValuePtr(_endChests, mapChallengeModeId);
}

void MythicPlusMgr::LoadStartDoors()
{
    uint32 oldMSTime = getMSTime();
    _startDoors.clear();

    //                                               0                   1             2          3          4          5
    if (QueryResult result = WorldDatabase.Query("SELECT MapChallengeModeID, GameObjectID, PositionX, PositionY, PositionZ, Orientation FROM mythic_plus_start_door"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 mapChallengeModeId = fields[0].GetUInt32();
            MythicPlusStartDoor door;
            door.GameObjectId = fields[1].GetUInt32();
            door.Pos.Relocate(fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat(), fields[5].GetFloat());

            if (!sMapChallengeModeStore.LookupEntry(mapChallengeModeId))
            {
                TC_LOG_ERROR("sql.sql", "Table `mythic_plus_start_door` has MapChallengeModeID {} missing from MapChallengeMode, skipped", mapChallengeModeId);
                continue;
            }

            GameObjectTemplate const* doorTemplate = sObjectMgr->GetGameObjectTemplate(door.GameObjectId);
            if (!doorTemplate || doorTemplate->type != GAMEOBJECT_TYPE_DOOR)
            {
                TC_LOG_ERROR("sql.sql", "Table `mythic_plus_start_door` (MapChallengeModeID {}) has GameObjectID {} that is not a door, skipped",
                    mapChallengeModeId, door.GameObjectId);
                continue;
            }

            _startDoors.emplace(mapChallengeModeId, door);
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} Mythic+ start doors in {} ms", _startDoors.size(), GetMSTimeDiffToNow(oldMSTime));
}

MythicPlusStartDoor const* MythicPlusMgr::GetStartDoor(uint32 mapChallengeModeId) const
{
    return Trinity::Containers::MapGetValuePtr(_startDoors, mapChallengeModeId);
}

void MythicPlusMgr::Initialize()
{
    LoadEndChests();
    LoadStartDoors();

    _seasonMaps.clear();
    _seasonAffixes.clear();
    _rotatingAffixes.clear();
    _alternatingAffixes = { };
    _finalAffix = 0;
    _hasLindormisGuidance = false;

    std::vector<uint32> levels = ParseList<uint32>(sConfigMgr->GetStringDefault("MythicPlus.AffixLevels", "5 7 10 12"));
    if (levels.size() == MAX_KEYSTONE_AFFIXES)
        std::copy(levels.begin(), levels.end(), _affixLevels.begin());
    else
        TC_LOG_ERROR("server.loading", "MythicPlus.AffixLevels needs {} keystone levels, using 5 7 10 12", MAX_KEYSTONE_AFFIXES);

    _affixOverride = { };
    std::vector<int32> affixOverride = ParseList<int32>(sConfigMgr->GetStringDefault("MythicPlus.Affixes", ""));
    _hasAffixOverride = false;
    for (std::size_t i = 0; i < affixOverride.size() && i < MAX_KEYSTONE_AFFIXES; ++i)
    {
        if (affixOverride[i] && !sKeystoneAffixStore.LookupEntry(affixOverride[i]))
        {
            TC_LOG_ERROR("server.loading", "MythicPlus.Affixes: {} is not a KeystoneAffix.db2 id, the weekly rotation is used", affixOverride[i]);
            _hasAffixOverride = false;
            break;
        }
        _affixOverride[i] = affixOverride[i];
        _hasAffixOverride = true;
    }

    DisplaySeasonEntry const* displaySeason = sDB2Manager.GetActiveDisplaySeason();
    if (!displaySeason)
    {
        TC_LOG_INFO("server.loading", "Mythic+: no active DisplaySeason, Mythic+ is inactive");
        return;
    }

    for (MythicPlusSeasonTrackedMapEntry const* trackedMap : sMythicPlusSeasonTrackedMapStore)
        if (trackedMap->DisplaySeasonID == displaySeason->ID && sMapChallengeModeStore.LookupEntry(trackedMap->MapChallengeModeID))
            _seasonMaps.push_back(trackedMap->MapChallengeModeID);

    std::vector<MythicPlusSeasonTrackedAffixEntry const*> trackedAffixes;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : sMythicPlusSeasonTrackedAffixStore)
        if (trackedAffix->DisplaySeasonID == displaySeason->ID && sKeystoneAffixStore.LookupEntry(trackedAffix->KeystoneAffixID))
            trackedAffixes.push_back(trackedAffix);

    std::sort(trackedAffixes.begin(), trackedAffixes.end(), [](MythicPlusSeasonTrackedAffixEntry const* a, MythicPlusSeasonTrackedAffixEntry const* b) { return a->ID < b->ID; });

    int32 highestBonusRating = 0;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : trackedAffixes)
    {
        _seasonAffixes.push_back(trackedAffix->KeystoneAffixID);
        if (trackedAffix->KeystoneAffixID == KEYSTONE_AFFIX_LINDORMIS_GUIDANCE)
            _hasLindormisGuidance = true;
        if (trackedAffix->BonusRating > highestBonusRating)
        {
            highestBonusRating = trackedAffix->BonusRating;
            _finalAffix = trackedAffix->KeystoneAffixID;
        }
    }

    bool hasTyrannical = false, hasFortified = false;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : trackedAffixes)
    {
        if (trackedAffix->KeystoneAffixID == KEYSTONE_AFFIX_TYRANNICAL)
            hasTyrannical = true;
        else if (trackedAffix->KeystoneAffixID == KEYSTONE_AFFIX_FORTIFIED)
            hasFortified = true;
        else if (trackedAffix->KeystoneAffixID != _finalAffix && trackedAffix->BonusRating > 0)
            _rotatingAffixes.push_back(trackedAffix->KeystoneAffixID);
    }

    if (hasTyrannical && hasFortified)
        _alternatingAffixes = { KEYSTONE_AFFIX_TYRANNICAL, KEYSTONE_AFFIX_FORTIFIED };
    else if (hasTyrannical || hasFortified)
        _alternatingAffixes = { hasTyrannical ? KEYSTONE_AFFIX_TYRANNICAL : KEYSTONE_AFFIX_FORTIFIED, 0 };

    KeystoneAffixes weekly = GetWeeklyAffixes();
    TC_LOG_INFO("server.loading", "Mythic+: DisplaySeason {} has {} pool maps ({}), {} affixes ({}); week {} affixes {} {} {} {}{} at keystone levels {} {} {} {}",
        displaySeason->ID, _seasonMaps.size(), fmt::join(_seasonMaps, " "), _seasonAffixes.size(), fmt::join(_seasonAffixes, " "),
        GetWeekNumber(), weekly[0], weekly[1], weekly[2], weekly[3], _hasAffixOverride ? " (MythicPlus.Affixes override)" : "",
        _affixLevels[0], _affixLevels[1], _affixLevels[2], _affixLevels[3]);
    TC_LOG_INFO("server.loading", "Mythic+: Lindormi's Guidance ({}) {} on keystone levels {}-{}", KEYSTONE_AFFIX_LINDORMIS_GUIDANCE,
        _hasLindormisGuidance ? "active" : "not tracked by the season, not active", KEYSTONE_LINDORMIS_GUIDANCE_MIN_LEVEL, KEYSTONE_LINDORMIS_GUIDANCE_MAX_LEVEL);
}

void MythicPlusMgr::ProcessAsyncCallbacks()
{
    _transactionCallbacks.ProcessReadyCallbacks();
    _queryCallbacks.ProcessReadyCallbacks();
}

bool MythicPlusMgr::IsActive() const
{
    return GetSeason() != nullptr && GetDisplaySeason() != nullptr && !_seasonMaps.empty();
}

MythicPlusSeasonEntry const* MythicPlusMgr::GetSeason() const
{
    return sDB2Manager.GetActiveMythicPlusSeason();
}

DisplaySeasonEntry const* MythicPlusMgr::GetDisplaySeason() const
{
    return sDB2Manager.GetActiveDisplaySeason();
}

int32 MythicPlusMgr::GetSeasonNumber() const
{
    DisplaySeasonEntry const* displaySeason = GetDisplaySeason();
    return displaySeason ? displaySeason->Season : 0;
}

bool MythicPlusMgr::IsSeasonMap(int32 mapChallengeModeId) const
{
    return std::find(_seasonMaps.begin(), _seasonMaps.end(), mapChallengeModeId) != _seasonMaps.end();
}

uint32 MythicPlusMgr::GetWeekNumber() const
{
    // the week that ends at the next weekly reset
    return uint32((sWorld->GetNextWeeklyQuestsResetTime() - 1) / WEEK);
}

KeystoneAffixes MythicPlusMgr::GetWeeklyAffixes() const
{
    if (_hasAffixOverride)
        return _affixOverride;

    uint32 week = GetWeekNumber();
    KeystoneAffixes affixes = { };
    if (!_rotatingAffixes.empty())
        affixes[0] = _rotatingAffixes[week % _rotatingAffixes.size()];

    bool swap = (week % 2) != 0 && _alternatingAffixes[1];
    affixes[1] = _alternatingAffixes[swap ? 1 : 0];
    affixes[2] = _alternatingAffixes[swap ? 0 : 1];
    affixes[3] = _finalAffix;
    return affixes;
}

KeystoneAffixes MythicPlusMgr::GetKeystoneAffixes(uint32 keystoneLevel) const
{
    KeystoneAffixes weekly = GetWeeklyAffixes();
    KeystoneAffixes affixes = { };
    std::size_t count = 0;
    // the final affix (slot 4) replaces the rotating affix (slot 1) on a keystone that reaches its level
    bool finalAffixActive = weekly[3] && keystoneLevel >= _affixLevels[3];
    for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
    {
        if (i == 0 && finalAffixActive)
            continue;
        if (weekly[i] && keystoneLevel >= _affixLevels[i])
            affixes[count++] = weekly[i];
    }

    if (_hasLindormisGuidance && keystoneLevel >= KEYSTONE_LINDORMIS_GUIDANCE_MIN_LEVEL && keystoneLevel <= KEYSTONE_LINDORMIS_GUIDANCE_MAX_LEVEL
        && count < MAX_KEYSTONE_AFFIXES && std::ranges::find(affixes, KEYSTONE_AFFIX_LINDORMIS_GUIDANCE) == affixes.end())
        affixes[count++] = KEYSTONE_AFFIX_LINDORMIS_GUIDANCE;
    return affixes;
}

void MythicPlusMgr::SetKeystone(Item* keystone, Player* owner, int32 mapChallengeModeId, uint32 level)
{
    KeystoneAffixes affixes = sMythicPlusMgr->GetKeystoneAffixes(level);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID, mapChallengeModeId);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL, level);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1, affixes[0]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2, affixes[1]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3, affixes[2]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_4, affixes[3]);
    keystone->SetState(ITEM_CHANGED, owner);
}

Item* MythicPlusMgr::GiveKeystone(Player* player, int32 mapChallengeModeId, uint32 level, bool& created, std::string& error)
{
    created = false;
    if (!sMapChallengeModeStore.LookupEntry(mapChallengeModeId))
    {
        error = Trinity::StringFormat("{} is not a MapChallengeMode.db2 id.", mapChallengeModeId);
        return nullptr;
    }

    if (level < 2 || level > 99)
    {
        error = Trinity::StringFormat("Keystone level {} is out of range (2-99).", level);
        return nullptr;
    }

    Item* keystone = player->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
    if (!keystone)
    {
        ItemPosCountVec dest;
        InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, MYTHIC_KEYSTONE_ITEM_ID, 1);
        if (msg != EQUIP_ERR_OK)
        {
            player->SendEquipError(msg, nullptr, nullptr, MYTHIC_KEYSTONE_ITEM_ID);
            error = Trinity::StringFormat("Cannot store item {} (InventoryResult {}).", MYTHIC_KEYSTONE_ITEM_ID, uint32(msg));
            return nullptr;
        }

        keystone = player->StoreNewItem(dest, MYTHIC_KEYSTONE_ITEM_ID, true);
        if (!keystone)
        {
            error = Trinity::StringFormat("Cannot create item {}.", MYTHIC_KEYSTONE_ITEM_ID);
            return nullptr;
        }
        created = true;
    }

    SetKeystone(keystone, player, mapChallengeModeId, level);
    if (created)
        player->SendNewItem(keystone, 1, true, false);
    return keystone;
}

float MythicPlusMgr::GetBaseScore(uint32 level) const
{
    if (!level)
        return 0.0f;

    uint32 affixLevels = uint32(std::ranges::count_if(_affixLevels, [level](uint32 affixLevel) { return affixLevel && affixLevel <= level; }));
    return MYTHIC_PLUS_SCORE_BASE + MYTHIC_PLUS_SCORE_PER_LEVEL * float(level) + MYTHIC_PLUS_SCORE_PER_AFFIX_LEVEL * float(affixLevels);
}

float MythicPlusMgr::ComputeRunScore(uint32 level, uint32 durationMs, uint32 timeLimitMs) const
{
    if (!level || !timeLimitMs)
        return 0.0f;

    if (durationMs <= timeLimitMs)
    {
        float timeLeft = float(timeLimitMs - durationMs) / float(timeLimitMs);
        return GetBaseScore(level) + MYTHIC_PLUS_SCORE_TIME_BONUS * std::min(1.0f, timeLeft / MYTHIC_PLUS_SCORE_TIME_BONUS_FRACTION);
    }

    float timeOver = float(durationMs - timeLimitMs) / float(timeLimitMs);
    if (timeOver > MYTHIC_PLUS_SCORE_OVER_TIME_FRACTION)
        return 0.0f;

    float penalty = MYTHIC_PLUS_SCORE_OVER_TIME_PENALTY + MYTHIC_PLUS_SCORE_TIME_BONUS * timeOver / MYTHIC_PLUS_SCORE_TIME_BONUS_FRACTION;
    return std::max(0.0f, GetBaseScore(level) - penalty);
}

float MythicPlusMgr::GetStoredRunScore(int32 mapChallengeModeId, uint32 level, int32 durationMs, float runScore) const
{
    if (runScore > 0.0f)
        return runScore;

    MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
    if (!challengeMode || durationMs <= 0)
        return 0.0f;

    return ComputeRunScore(level, uint32(durationMs), uint32(challengeMode->CriteriaCount[0]) * IN_MILLISECONDS);
}

std::vector<MythicPlusScoredRun> MythicPlusMgr::GetPlayerBestRuns(Player const* player) const
{
    std::vector<MythicPlusScoredRun> bestRuns;
    WorldPackets::MythicPlus::DungeonScoreData const& data = player->m_activePlayerData->DungeonScore;
    int32 season = GetSeasonNumber();
    for (WorldPackets::MythicPlus::DungeonScoreSeasonData const& seasonData : data.Seasons)
    {
        if (seasonData.Season != season)
            continue;

        for (WorldPackets::MythicPlus::DungeonScoreMapData const& mapData : seasonData.SeasonMaps)
            for (WorldPackets::MythicPlus::DungeonScoreBestRunForAffix const& bestRun : mapData.BestRuns)
                bestRuns.push_back({ .Run = bestRun.Run, .Score = bestRun.Score });
    }
    return bestRuns;
}

float MythicPlusMgr::GetPlayerMapScore(Player const* player, int32 mapChallengeModeId) const
{
    float score = 0.0f;
    for (MythicPlusScoredRun const& bestRun : GetPlayerBestRuns(player))
        if (bestRun.Run.MapChallengeModeID == mapChallengeModeId)
            score = std::max(score, bestRun.Score);
    return score;
}

float MythicPlusMgr::GetPlayerRating(Player const* player) const
{
    float rating = 0.0f;
    for (MythicPlusScoredRun const& bestRun : GetPlayerBestRuns(player))
        if (IsSeasonMap(bestRun.Run.MapChallengeModeID))
            rating += bestRun.Score;
    return rating;
}

void MythicPlusMgr::SetPlayerBestRuns(Player* player, std::vector<MythicPlusScoredRun> const& bestRuns, int32 totalRuns) const
{
    WorldPackets::MythicPlus::DungeonScoreSummary summary;
    WorldPackets::MythicPlus::DungeonScoreSeasonData seasonData;
    seasonData.Season = GetSeasonNumber();

    float rating = 0.0f;
    KeystoneAffixes weekly = GetWeeklyAffixes();
    for (MythicPlusScoredRun const& bestRun : bestRuns)
    {
        if (!IsSeasonMap(bestRun.Run.MapChallengeModeID))
            continue;

        rating += bestRun.Score;

        WorldPackets::MythicPlus::DungeonScoreMapSummary& mapSummary = summary.Runs.emplace_back();
        mapSummary.ChallengeModeID = bestRun.Run.MapChallengeModeID;
        mapSummary.MapScore = bestRun.Score;
        mapSummary.BestRunLevel = int32(bestRun.Run.Level);
        mapSummary.BestRunDurationMS = bestRun.Run.DurationMs;
        mapSummary.FinishedSuccess = bestRun.Run.Completed;

        // one best run per map: the season has no Fortified/Tyrannical split, the run is listed under its first affix
        // (the week's first affix for a run without affixes)
        WorldPackets::MythicPlus::DungeonScoreMapData& mapData = seasonData.SeasonMaps.emplace_back();
        mapData.MapChallengeModeID = bestRun.Run.MapChallengeModeID;
        mapData.OverAllScore = bestRun.Score;
        WorldPackets::MythicPlus::DungeonScoreBestRunForAffix& affixRun = mapData.BestRuns.emplace_back();
        affixRun.KeystoneAffixID = bestRun.Run.KeystoneAffixIDs[0];
        for (int32 affixId : weekly)
            if (!affixRun.KeystoneAffixID && affixId)
                affixRun.KeystoneAffixID = affixId;
        affixRun.Run = bestRun.Run;
        affixRun.Score = bestRun.Score;
    }

    summary.OverallScoreCurrentSeason = rating;
    seasonData.SeasonScore = rating;

    WorldPackets::MythicPlus::DungeonScoreData data;
    data.TotalRuns = totalRuns;
    data.Seasons.push_back(std::move(seasonData));

    player->SetDungeonScore(std::move(summary), std::move(data));
}

void MythicPlusMgr::LoadPlayerScore(Player* player, PreparedQueryResult result) const
{
    std::vector<MythicPlusScoredRun> bestRuns;
    int32 totalRuns = 0;
    if (result)
    {
        do
        {
            //          0                   1      2           3          4               5
            // SELECT mapChallengeModeId, level, durationMs, startTime, completionTime, completedInTime,
            //          6       7       8       9       10        11
            //        affix1, affix2, affix3, affix4, runScore, season
            Field* fields = result->Fetch();
            MythicPlusScoredRun scored;
            scored.Run.MapChallengeModeID = fields[0].GetInt32();
            scored.Run.Level = fields[1].GetUInt32();
            scored.Run.DurationMs = fields[2].GetInt32();
            scored.Run.StartDate = fields[3].GetInt64();
            scored.Run.CompletionDate = fields[4].GetInt64();
            scored.Run.Completed = fields[5].GetUInt8() != 0;
            for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
                scored.Run.KeystoneAffixIDs[i] = fields[6 + i].GetInt32();
            scored.Run.Season = fields[11].GetInt32();
            scored.Score = GetStoredRunScore(scored.Run.MapChallengeModeID, scored.Run.Level, scored.Run.DurationMs, fields[10].GetFloat());
            scored.Run.RunScore = scored.Score;
            ++totalRuns;

            auto itr = std::ranges::find_if(bestRuns, [&](MythicPlusScoredRun const& best) { return best.Run.MapChallengeModeID == scored.Run.MapChallengeModeID; });
            if (itr == bestRuns.end())
                bestRuns.push_back(std::move(scored));
            else if (scored.Score > itr->Score)
                *itr = std::move(scored);
        } while (result->NextRow());
    }

    SetPlayerBestRuns(player, bestRuns, totalRuns);

    float rating = 0.0f;
    for (MythicPlusScoredRun const& bestRun : bestRuns)
        if (IsSeasonMap(bestRun.Run.MapChallengeModeID))
            rating += bestRun.Score;
    TC_LOG_INFO("server.mythicplus", "Mythic+: {} loaded {} runs of season {}: {} dungeon scores, rating {:.1f}", player->GetName(), totalRuns,
        GetSeasonNumber(), bestRuns.size(), rating);
}

float MythicPlusMgr::AddPlayerRun(Player* player, WorldPackets::MythicPlus::MythicPlusRun const& run, float score) const
{
    std::vector<MythicPlusScoredRun> bestRuns = GetPlayerBestRuns(player);
    float previous = 0.0f;
    auto itr = std::ranges::find_if(bestRuns, [&](MythicPlusScoredRun const& best) { return best.Run.MapChallengeModeID == run.MapChallengeModeID; });
    if (itr != bestRuns.end())
        previous = itr->Score;

    MythicPlusScoredRun scored{ .Run = run, .Score = score };
    scored.Run.RunScore = score;
    scored.Run.Members.clear();
    if (itr == bestRuns.end())
        bestRuns.push_back(std::move(scored));
    else if (score > itr->Score)
        *itr = std::move(scored);

    SetPlayerBestRuns(player, bestRuns, player->m_activePlayerData->DungeonScore->TotalRuns + 1);
    return previous;
}

bool MythicPlusMgr::SelectEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level, MythicPlusLootResult& result) const
{
    result.PlayerGuid = player->GetGUID();
    result.PlayerName = player->GetName();
    std::vector<uint32> const* loot = sWeeklyRewardMgr->GetDungeonLoot(uint32(challengeMode->MapID));
    std::vector<uint32> candidates;
    if (loot)
        for (uint32 itemId : *loot)
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
                if (proto->IsUsableByLootSpecialization(player, false))
                    candidates.push_back(itemId);

    if (candidates.empty())
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: no Encounter Journal loot of map {} for {}'s loot specialization, no end-of-run item",
            challengeMode->MapID, player->GetName());
        return false;
    }

    result.ItemId = Trinity::Containers::SelectRandomContainerElement(candidates);
    result.BonusListIDs = ItemBonusMgr::GetBonusListsForItem(result.ItemId, ItemBonusMgr::ItemBonusGenerationParams(ItemContext::MythicPlus_End_of_Run, int32(level)));

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(result.ItemId);
    BonusData bonusData;
    bonusData.Initialize(proto);
    for (int32 bonusListId : result.BonusListIDs)
        bonusData.AddBonusList(bonusListId);
    result.ItemLevel = Item::GetItemLevel(proto, bonusData, player->GetLevel(), 0, 0, 0, 0, false, 0, 0);
    return true;
}

bool MythicPlusMgr::GiveEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, MythicPlusLootResult& result) const
{
    ItemPosCountVec dest;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, result.ItemId, 1) != EQUIP_ERR_OK)
        return MailEndOfRunItem(player, challengeMode, result);

    Item* item = player->StoreNewItem(dest, result.ItemId, true, 0, GuidSet(), ItemContext::MythicPlus_End_of_Run, &result.BonusListIDs);
    if (!item)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: end-of-run item {} for {} could not be created", result.ItemId, player->GetName());
        return false;
    }

    player->SendNewItem(item, 1, true, false, true);
    return true;
}

bool MythicPlusMgr::MailEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, MythicPlusLootResult& result) const
{
    Item* item = Item::CreateItem(result.ItemId, 1, ItemContext::MythicPlus_End_of_Run, player, false);
    if (!item)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: end-of-run item {} for {} could not be created", result.ItemId, player->GetName());
        return false;
    }

    item->SetBonuses(result.BonusListIDs);
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    item->SaveToDB(trans);
    MailDraft(challengeMode->Name[player->GetSession()->GetSessionDbcLocale()], "").AddItem(item)
        .SendMailTo(trans, player, MailSender(MAIL_NORMAL, UI64LIT(0), MAIL_STATIONERY_GM));
    CharacterDatabase.CommitTransaction(trans);
    result.Mailed = true;
    return true;
}

bool MythicPlusMgr::AwardEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level, MythicPlusLootResult& result) const
{
    return SelectEndOfRunItem(player, challengeMode, level, result) && GiveEndOfRunItem(player, challengeMode, result);
}

std::vector<MythicPlusLootResult> MythicPlusMgr::SelectEndOfRunLoot(std::vector<Player*> const& members, MapChallengeModeEntry const* challengeMode, uint32 level, bool inTime) const
{
    std::vector<MythicPlusLootResult> results;
    if (members.empty())
        return results;

    uint32 count = MYTHIC_PLUS_END_OF_RUN_ITEMS + (inTime ? MYTHIC_PLUS_END_OF_RUN_TIMED_ITEMS : 0);
    for (uint32 i = 0; i < count; ++i)
    {
        Player* receiver = Trinity::Containers::SelectRandomContainerElement(members);
        MythicPlusLootResult result;
        if (!SelectEndOfRunItem(receiver, challengeMode, level, result))
            continue;

        TC_LOG_INFO("server.mythicplus", "Mythic+: end-of-run item {} of {} for keystone {} +{} ({}): {} gets item {} bonus lists [{}] item level {}",
            i + 1, count, challengeMode->ID, level, inTime ? "in time" : "over time", result.PlayerName, result.ItemId, fmt::join(result.BonusListIDs, " "),
            result.ItemLevel);
        results.push_back(std::move(result));
    }
    return results;
}
