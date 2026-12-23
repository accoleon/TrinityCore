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

#include "WeeklyRewards.h"
#include "CharacterDatabase.h"
#include "Containers.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "MythicPlusMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "RealmList.h"
#include "StringConvert.h"
#include "Util.h"
#include "WeeklyRewardsPackets.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <limits>
#include <tuple>
#include <unordered_set>
#include <fmt/ranges.h>

namespace
{
// a vault object the claim must be made at
constexpr float WEEKLY_REWARD_CHEST_CLAIM_RANGE = 15.0f;

// the Concession reward: one Nebulous Voidcore, the currency the client itself lists for a Concession slot without rewards
constexpr uint32 WEEKLY_REWARD_CONCESSION_CURRENCY = 3513;
// the Nebulous Voidcore every BonusRoll.db2 row spends and the currency window lists; nothing spends the listed one
constexpr uint32 WEEKLY_REWARD_CONCESSION_CREDIT = 3418;
constexpr uint32 WEEKLY_REWARD_CONCESSION_QUANTITY = 1;

// the raid difficulties in vault order (Looking For Raid lowest); 0 for any other difficulty
int32 GetRaidDifficultyOrder(int32 difficultyId)
{
    switch (difficultyId)
    {
        case DIFFICULTY_LFR_NEW:        return 1;
        case DIFFICULTY_NORMAL_RAID:    return 2;
        case DIFFICULTY_HEROIC_RAID:    return 3;
        case DIFFICULTY_MYTHIC_RAID:    return 4;
        default:                        return 0;
    }
}

ItemContext GetRaidItemContext(int32 difficultyId)
{
    switch (difficultyId)
    {
        case DIFFICULTY_LFR_NEW:        return ItemContext::Raid_Raid_Finder;
        case DIFFICULTY_HEROIC_RAID:    return ItemContext::Raid_Heroic;
        case DIFFICULTY_MYTHIC_RAID:    return ItemContext::Raid_Mythic;
        default:                        return ItemContext::Raid_Normal;
    }
}

uint32 ComputeItemLevel(ItemTemplate const* proto, std::vector<int32> const& bonusListIDs, uint32 playerLevel)
{
    BonusData bonusData;
    bonusData.Initialize(proto);
    for (int32 bonusListId : bonusListIDs)
        bonusData.AddBonusList(bonusListId);

    return Item::GetItemLevel(proto, bonusData, playerLevel, 0, 0, 0, 0, false, 0, 0);
}
}

void PlayerWeeklyRewards::LoadFromDB(PreparedQueryResult progress, PreparedQueryResult choices)
{
    _activities.clear();
    _choices.clear();
    _nextRunId = 1;

    if (progress)
    {
        do
        {
            //          0      1       2                3              4               5      6      7            8
            // SELECT runId, period, displaySeasonId, thresholdType, activityTierId, level, mapId, encounterId, completionTime
            Field* fields = progress->Fetch();
            WeeklyRewardActivityRecord& activity = _activities.emplace_back();
            activity.RunId = fields[0].GetUInt32();
            activity.Period = fields[1].GetUInt32();
            activity.DisplaySeasonId = fields[2].GetUInt32();
            activity.ThresholdType = fields[3].GetUInt8();
            activity.ActivityTierId = fields[4].GetUInt32();
            activity.Level = fields[5].GetInt32();
            activity.MapId = fields[6].GetUInt32();
            activity.EncounterId = fields[7].GetUInt32();
            activity.CompletionTime = fields[8].GetInt64();
            _nextRunId = std::max(_nextRunId, activity.RunId + 1);
        } while (progress->NextRow());
    }

    if (choices)
    {
        do
        {
            //           0           1             2       3                4               5      6      7           8
            // SELECT thresholdId, rewardIndex, period, displaySeasonId, activityTierId, level, mapId, rewardType, rewardId,
            //          9         10           11            12         13             14
            //        quantity, itemContext, bonusListIDs, itemLevel, generatedTime, claimed
            Field* fields = choices->Fetch();
            WeeklyRewardChoice& choice = _choices.emplace_back();
            choice.ThresholdId = fields[0].GetUInt32();
            choice.RewardIndex = fields[1].GetUInt8();
            choice.Period = fields[2].GetUInt32();
            choice.DisplaySeasonId = fields[3].GetUInt32();
            choice.ActivityTierId = fields[4].GetUInt32();
            choice.Level = fields[5].GetInt32();
            choice.MapId = fields[6].GetUInt32();
            choice.RewardType = WeeklyRewardType(fields[7].GetUInt8());
            choice.RewardId = fields[8].GetUInt32();
            choice.Quantity = fields[9].GetUInt32();
            choice.Context = fields[10].GetUInt8();
            for (std::string_view token : Trinity::Tokenize(fields[11].GetStringView(), ' ', false))
                if (Optional<int32> bonusListId = Trinity::StringTo<int32>(token))
                    choice.BonusListIDs.push_back(*bonusListId);
            choice.ItemLevel = fields[12].GetUInt32();
            choice.GeneratedTime = fields[13].GetInt64();
            choice.Claimed = fields[14].GetUInt8() != 0;
        } while (choices->NextRow());
    }
}

void PlayerWeeklyRewards::OnLogin()
{
    uint32 currentPeriod = sWeeklyRewardMgr->GetCurrentPeriod();
    if (std::ranges::any_of(_activities, [currentPeriod](WeeklyRewardActivityRecord const& activity) { return activity.Period < currentPeriod; }))
        GenerateRewards(false);

    UpdateAvailableRewardsField();
}

bool PlayerWeeklyRewards::HasUnclaimedRewards() const
{
    return !_choices.empty() && std::ranges::none_of(_choices, &WeeklyRewardChoice::Claimed);
}

void PlayerWeeklyRewards::UpdateAvailableRewardsField()
{
    _owner->SetWeeklyRewardsPeriodSinceOrigin(HasUnclaimedRewards() ? std::max<uint32>(sWeeklyRewardMgr->GetPeriodSinceOrigin(), 1) : 0);
}

std::vector<WeeklyRewardActivityRecord const*> PlayerWeeklyRewards::SortActivities(std::vector<WeeklyRewardActivityRecord const*> activities)
{
    std::ranges::stable_sort(activities, [](WeeklyRewardActivityRecord const* a, WeeklyRewardActivityRecord const* b)
    {
        return sWeeklyRewardMgr->GetActivityRank(*a) > sWeeklyRewardMgr->GetActivityRank(*b);
    });
    return activities;
}

std::vector<WeeklyRewardActivityRecord const*> PlayerWeeklyRewards::GetActivitiesOfPeriod(uint8 type, uint32 period) const
{
    std::vector<WeeklyRewardActivityRecord const*> activities;
    for (WeeklyRewardActivityRecord const& activity : _activities)
        if (activity.ThresholdType == type && activity.Period == period)
            activities.push_back(&activity);

    return SortActivities(std::move(activities));
}

void PlayerWeeklyRewards::AddActivity(WeeklyRewardChestThresholdType type, uint32 activityTierId, int32 level, uint32 mapId, uint32 encounterId)
{
    WeeklyRewardActivityRecord& activity = _activities.emplace_back();
    activity.RunId = _nextRunId++;
    activity.Period = sWeeklyRewardMgr->GetCurrentPeriod();
    activity.DisplaySeasonId = sWeeklyRewardMgr->GetDisplaySeasonId();
    activity.ThresholdType = uint8(type);
    activity.ActivityTierId = activityTierId;
    activity.Level = level;
    activity.MapId = mapId;
    activity.EncounterId = encounterId;
    activity.CompletionTime = GameTime::GetGameTime();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_WEEKLY_REWARD_PROGRESS);
    uint8 index = 0;
    stmt->setUInt64(index++, _owner->GetGUID().GetCounter());
    stmt->setUInt32(index++, activity.RunId);
    stmt->setUInt32(index++, activity.Period);
    stmt->setUInt32(index++, activity.DisplaySeasonId);
    stmt->setUInt8(index++, activity.ThresholdType);
    stmt->setUInt32(index++, activity.ActivityTierId);
    stmt->setInt32(index++, activity.Level);
    stmt->setUInt32(index++, activity.MapId);
    stmt->setUInt32(index++, activity.EncounterId);
    stmt->setInt64(index++, activity.CompletionTime);
    CharacterDatabase.DirectExecute(stmt);

    std::size_t weekCount = GetActivitiesOfPeriod(uint8(type), activity.Period).size();
    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} completed type {} activity tier {} (difficulty {}) level {} map {} encounter {}: run {}, {} this week (period {})",
        _owner->GetName(), uint32(type), activityTierId, sWeeklyRewardMgr->GetActivityTierDifficulty(activityTierId), level, mapId, encounterId,
        activity.RunId, weekCount, activity.Period);

    SendProgress();
}

void PlayerWeeklyRewards::AddRaidEncounter(uint32 dungeonEncounterId, uint32 mapId, Difficulty difficulty)
{
    uint32 currentPeriod = sWeeklyRewardMgr->GetCurrentPeriod();
    auto itr = std::ranges::find_if(_activities, [&](WeeklyRewardActivityRecord const& activity)
    {
        return activity.ThresholdType == uint8(WeeklyRewardChestThresholdType::Raid) && activity.Period == currentPeriod
            && activity.EncounterId == dungeonEncounterId;
    });

    if (itr == _activities.end())
    {
        AddActivity(WeeklyRewardChestThresholdType::Raid, 0, int32(difficulty), mapId, dungeonEncounterId);
        return;
    }

    if (GetRaidDifficultyOrder(difficulty) <= GetRaidDifficultyOrder(itr->Level))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} killed DungeonEncounter {} on difficulty {}: already counted this week on difficulty {}",
            _owner->GetName(), dungeonEncounterId, int32(difficulty), itr->Level);
        return;
    }

    int32 previous = itr->Level;
    itr->Level = int32(difficulty);
    itr->CompletionTime = GameTime::GetGameTime();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_CHARACTER_WEEKLY_REWARD_PROGRESS_LEVEL);
    stmt->setInt32(0, itr->Level);
    stmt->setInt64(1, itr->CompletionTime);
    stmt->setUInt64(2, _owner->GetGUID().GetCounter());
    stmt->setUInt32(3, itr->RunId);
    CharacterDatabase.DirectExecute(stmt);

    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} killed DungeonEncounter {} on difficulty {}: the week's kill (run {}) rises from difficulty {}",
        _owner->GetName(), dungeonEncounterId, int32(difficulty), itr->RunId, previous);

    SendProgress();
}

bool PlayerWeeklyRewards::GenerateSlotReward(WeeklyRewardChestThresholdEntry const* threshold, WeeklyRewardActivityRecord const* source,
    std::size_t activityCount, std::unordered_set<uint32>& usedItems, WeeklyRewardChoice& choice) const
{
    WeeklyRewardChestThresholdType type = WeeklyRewardChestThresholdType(threshold->Type);
    std::vector<uint32> pool;
    std::string poolName;
    ItemContext context = ItemContext::Dungeon_Heroic_Jackpot;
    Optional<int32> keystoneLevel;
    int32 difficultyId = 0;
    int32 raidLootTier = 0;
    switch (type)
    {
        case WeeklyRewardChestThresholdType::Raid:
        {
            // a kill's level is its DifficultyID; the item comes from the boss's loot on the raid item context of that difficulty
            difficultyId = source->Level;
            context = GetRaidItemContext(difficultyId);
            raidLootTier = WeeklyRewardMgr::GetRaidLootTier(source->EncounterId);
            if (std::vector<uint32> const* loot = sWeeklyRewardMgr->GetEncounterLoot(source->EncounterId))
                pool = *loot;
            poolName = Trinity::StringFormat("DungeonEncounter {}", source->EncounterId);
            break;
        }
        case WeeklyRewardChestThresholdType::World:
        {
            // delves and Prey hunts have no Encounter Journal loot: the pool is the season's Mythic+ dungeons
            difficultyId = sWeeklyRewardMgr->GetActivityTierDifficulty(source->ActivityTierId);
            pool = sWeeklyRewardMgr->GetSeasonDungeonLoot();
            poolName = "the season dungeons";
            break;
        }
        default:
        {
            // the vault's own item contexts: Mythic Keystone with the keystone level, Mythic and Heroic dungeons
            difficultyId = sWeeklyRewardMgr->GetActivityTierDifficulty(source->ActivityTierId);
            if (difficultyId == DIFFICULTY_MYTHIC_KEYSTONE)
            {
                context = ItemContext::MythicPlus_Jackpot;
                keystoneLevel = source->Level;
            }
            else if (difficultyId == DIFFICULTY_MYTHIC)
                context = ItemContext::Dungeon_Mythic_Jackpot;

            if (std::vector<uint32> const* loot = sWeeklyRewardMgr->GetDungeonLoot(source->MapId))
                pool = *loot;
            poolName = Trinity::StringFormat("map {}", source->MapId);
            break;
        }
    }

    std::vector<uint32> candidates;
    for (uint32 itemId : pool)
        if (!usedItems.contains(itemId))
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
                if (proto->IsUsableByLootSpecialization(_owner, false))
                    candidates.push_back(itemId);

    if (candidates.empty())
        for (uint32 itemId : pool)
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
                if (proto->IsUsableByLootSpecialization(_owner, false))
                    candidates.push_back(itemId);

    if (candidates.empty())
    {
        TC_LOG_ERROR("server.weeklyrewards", "WeeklyRewards: {} slot {} ({}): no Encounter Journal loot for the loot specialization, the slot gets no reward",
            _owner->GetName(), threshold->ID, poolName);
        return false;
    }

    uint32 itemId = Trinity::Containers::SelectRandomContainerElement(candidates);
    usedItems.insert(itemId);
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);

    std::vector<int32> bonusListIDs = ItemBonusMgr::GetBonusListsForItem(itemId, ItemBonusMgr::ItemBonusGenerationParams(context, keystoneLevel));
    uint32 treeItemLevel = ComputeItemLevel(proto, bonusListIDs, _owner->GetLevel());
    int32 targetItemLevel = 0;
    std::string targetSource;
    if (type == WeeklyRewardChestThresholdType::Raid)
    {
        // a raid item is on the track of its difficulty at the rank of the boss's loot tier (early 1 ... final 4)
        std::vector<int32> ranked = sWeeklyRewardMgr->SelectTrackRank(bonusListIDs, uint32(raidLootTier));
        if (!ranked.empty())
        {
            bonusListIDs = std::move(ranked);
            targetItemLevel = int32(ComputeItemLevel(proto, bonusListIDs, _owner->GetLevel()));
        }
        else
            TC_LOG_ERROR("server.weeklyrewards", "WeeklyRewards: {} slot {}: item {} bonus lists [{}] carry no upgrade track, the reward keeps item level {}",
                _owner->GetName(), threshold->ID, itemId, fmt::join(bonusListIDs, " "), treeItemLevel);
        targetSource = Trinity::StringFormat("raid loot tier {} track rank", raidLootTier);
    }
    else
    {
        targetItemLevel = sWeeklyRewardMgr->GetRewardItemLevel(source->ActivityTierId, source->Level);
        targetSource = "MythicPlusSeasonRewardLevels";
        if (targetItemLevel > 0 && int32(treeItemLevel) != targetItemLevel)
        {
            std::vector<int32> ranked = sWeeklyRewardMgr->SelectTrackRankForItemLevel(proto, bonusListIDs, _owner->GetLevel(), targetItemLevel);
            if (!ranked.empty())
                bonusListIDs = std::move(ranked);
            else
                TC_LOG_ERROR("server.weeklyrewards", "WeeklyRewards: {} slot {}: no upgrade track rank of item {} bonus lists [{}] gives item level {}, the reward keeps item level {}",
                    _owner->GetName(), threshold->ID, itemId, fmt::join(bonusListIDs, " "), targetItemLevel, treeItemLevel);
        }
    }
    uint32 itemLevel = ComputeItemLevel(proto, bonusListIDs, _owner->GetLevel());

    choice.ThresholdId = threshold->ID;
    choice.RewardIndex = 0;
    choice.Period = source->Period;
    choice.DisplaySeasonId = source->DisplaySeasonId ? source->DisplaySeasonId : sWeeklyRewardMgr->GetDisplaySeasonId();
    choice.ActivityTierId = source->ActivityTierId;
    choice.Level = source->Level;
    choice.MapId = source->MapId;
    choice.RewardType = WeeklyRewardType::Item;
    choice.RewardId = itemId;
    choice.Quantity = 1;
    choice.Context = uint8(context);
    choice.BonusListIDs = bonusListIDs;
    choice.ItemLevel = itemLevel;
    choice.Claimed = false;

    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} slot {} (type {} threshold {}, run {} of {}: activity tier {} difficulty {} level {} map {} encounter {}): item {} from {} context {} bonus lists [{}]: "
        "item level {} from the bonus tree, {} after the track rank ({} item level {})",
        _owner->GetName(), threshold->ID, int32(threshold->Type), threshold->Threshold, threshold->Threshold, activityCount, source->ActivityTierId,
        difficultyId, source->Level, source->MapId, source->EncounterId, itemId, poolName, uint32(context), fmt::join(bonusListIDs, " "), treeItemLevel, itemLevel,
        targetSource, targetItemLevel);
    return true;
}

uint32 PlayerWeeklyRewards::GenerateRewards(bool includeCurrentWeek)
{
    uint32 currentPeriod = sWeeklyRewardMgr->GetCurrentPeriod();
    uint32 lastPeriod = 0;
    bool any = false;
    for (WeeklyRewardActivityRecord const& activity : _activities)
    {
        if (!includeCurrentWeek && activity.Period >= currentPeriod)
            continue;

        lastPeriod = any ? std::max(lastPeriod, activity.Period) : activity.Period;
        any = true;
    }

    if (!any)
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} has no activity to generate rewards from (current period {})", _owner->GetName(), currentPeriod);
        return 0;
    }

    std::vector<WeeklyRewardChoice> choices;
    std::unordered_set<uint32> usedItems;
    time_t now = GameTime::GetGameTime();
    for (WeeklyRewardChestThresholdEntry const* threshold : sWeeklyRewardMgr->GetSeasonThresholds())
    {
        std::vector<WeeklyRewardActivityRecord const*> activities = GetActivitiesOfPeriod(uint8(threshold->Type), lastPeriod);
        if (threshold->Threshold <= 0 || activities.size() < std::size_t(threshold->Threshold))
            continue;

        WeeklyRewardActivityRecord const* source = activities[threshold->Threshold - 1];
        WeeklyRewardChoice choice;
        choice.GeneratedTime = now;
        if (GenerateSlotReward(threshold, source, activities.size(), usedItems, choice))
            choices.push_back(std::move(choice));
    }

    // the alternative to the slot items, offered beside them
    if (!choices.empty())
    {
        if (WeeklyRewardChestThresholdEntry const* concession = sWeeklyRewardMgr->GetConcessionThreshold())
        {
            WeeklyRewardChoice& choice = choices.emplace_back();
            choice.ThresholdId = concession->ID;
            choice.RewardIndex = 0;
            choice.Period = lastPeriod;
            choice.DisplaySeasonId = choices.front().DisplaySeasonId;
            choice.RewardType = WeeklyRewardType::Currency;
            choice.RewardId = WEEKLY_REWARD_CONCESSION_CURRENCY;
            choice.Quantity = WEEKLY_REWARD_CONCESSION_QUANTITY;
            choice.GeneratedTime = now;
            choice.Claimed = false;
            TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} slot {} (type {} Concession): currency {} x{}",
                _owner->GetName(), concession->ID, int32(concession->Type), choice.RewardId, choice.Quantity);
        }
    }

    uint32 progressBefore = includeCurrentWeek ? std::numeric_limits<uint32>::max() : currentPeriod;
    uint64 guid = _owner->GetGUID().GetCounter();
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHARACTER_WEEKLY_REWARD_CHOICES);
    stmt->setUInt64(0, guid);
    trans->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHARACTER_WEEKLY_REWARD_PROGRESS_BEFORE);
    stmt->setUInt64(0, guid);
    stmt->setUInt32(1, progressBefore);
    trans->Append(stmt);

    for (WeeklyRewardChoice const& choice : choices)
    {
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_WEEKLY_REWARD_CHOICE);
        uint8 index = 0;
        stmt->setUInt64(index++, guid);
        stmt->setUInt32(index++, choice.ThresholdId);
        stmt->setUInt8(index++, choice.RewardIndex);
        stmt->setUInt32(index++, choice.Period);
        stmt->setUInt32(index++, choice.DisplaySeasonId);
        stmt->setUInt32(index++, choice.ActivityTierId);
        stmt->setInt32(index++, choice.Level);
        stmt->setUInt32(index++, choice.MapId);
        stmt->setUInt8(index++, uint8(choice.RewardType));
        stmt->setUInt32(index++, choice.RewardId);
        stmt->setUInt32(index++, choice.Quantity);
        stmt->setUInt8(index++, choice.Context);
        stmt->setString(index++, fmt::format("{}", fmt::join(choice.BonusListIDs, " ")));
        stmt->setUInt32(index++, choice.ItemLevel);
        stmt->setInt64(index++, choice.GeneratedTime);
        trans->Append(stmt);
    }

    CharacterDatabase.DirectCommitTransaction(trans);

    std::erase_if(_activities, [progressBefore](WeeklyRewardActivityRecord const& activity) { return activity.Period < progressBefore; });
    _choices = std::move(choices);

    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: generated {} rewards for {} from period {} (current period {}{})",
        _choices.size(), _owner->GetName(), lastPeriod, currentPeriod, includeCurrentWeek ? ", the current week included" : "");

    UpdateAvailableRewardsField();
    if (_owner->IsInWorld())
    {
        SendProgress();
        SendRewards();
    }

    return uint32(_choices.size());
}

WeeklyRewardClaimResult PlayerWeeklyRewards::Claim(uint32 thresholdId)
{
    if (_choices.empty())
        return WeeklyRewardClaimResult::InvalidThreshold;

    if (std::ranges::any_of(_choices, &WeeklyRewardChoice::Claimed))
        return WeeklyRewardClaimResult::CountExceeded;

    auto itr = std::ranges::find(_choices, thresholdId, &WeeklyRewardChoice::ThresholdId);
    if (itr == _choices.end())
        return WeeklyRewardClaimResult::InvalidThreshold;

    if (!_owner->FindNearestGameObjectOfType(GAMEOBJECT_TYPE_WEEKLY_REWARD_CHEST, WEEKLY_REWARD_CHEST_CLAIM_RANGE))
        return WeeklyRewardClaimResult::LockFailure;

    WeeklyRewardChoice& choice = *itr;
    uint32 claimedItemLevel = 0;
    uint32 creditedCurrency = 0;
    if (choice.RewardType == WeeklyRewardType::Item)
    {
        ItemPosCountVec dest;
        InventoryResult msg = _owner->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, choice.RewardId, choice.Quantity);
        if (msg != EQUIP_ERR_OK)
            return WeeklyRewardClaimResult::InvalidSlot;

        Item* item = _owner->StoreNewItem(dest, choice.RewardId, true, 0, GuidSet(), ItemContext(choice.Context), &choice.BonusListIDs);
        if (!item)
            return WeeklyRewardClaimResult::DbError;

        _owner->SendNewItem(item, choice.Quantity, true, false, true);
        claimedItemLevel = item->GetItemLevel(_owner);
    }
    else if (choice.RewardType == WeeklyRewardType::Currency)
    {
        creditedCurrency = choice.RewardId == WEEKLY_REWARD_CONCESSION_CURRENCY ? WEEKLY_REWARD_CONCESSION_CREDIT : choice.RewardId;
        _owner->ModifyCurrency(creditedCurrency, int32(choice.Quantity), CurrencyGainSource::WeeklyRewardChest);
    }

    choice.Claimed = true;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_CHARACTER_WEEKLY_REWARD_CHOICE_CLAIMED);
    stmt->setInt64(0, GameTime::GetGameTime());
    stmt->setUInt64(1, _owner->GetGUID().GetCounter());
    stmt->setUInt32(2, choice.ThresholdId);
    stmt->setUInt8(3, choice.RewardIndex);
    CharacterDatabase.DirectExecute(stmt);

    UpdateAvailableRewardsField();

    if (choice.RewardType == WeeklyRewardType::Currency)
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} claimed slot {}: currency {} x{}", _owner->GetName(), choice.ThresholdId, creditedCurrency, choice.Quantity);
    else
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} claimed slot {}: item {} bonus lists [{}], item level {} (generated for item level {})",
            _owner->GetName(), choice.ThresholdId, choice.RewardId, fmt::join(choice.BonusListIDs, " "), claimedItemLevel, choice.ItemLevel);

    return WeeklyRewardClaimResult::Success;
}

void PlayerWeeklyRewards::SendProgress() const
{
    WorldPackets::WeeklyRewards::WeeklyRewardsProgressResult progress;
    progress.SeasonNumber = sMythicPlusMgr->GetSeasonNumber();
    if (!sWeeklyRewardMgr->IsEnabled())
    {
        progress.Result = 1; // NoSeason
        _owner->SendDirectMessage(progress.Write());
        return;
    }

    uint32 currentPeriod = sWeeklyRewardMgr->GetCurrentPeriod();

    // every raid row lists the week's boss kills, each at its best difficulty
    std::vector<WorldPackets::WeeklyRewards::WeeklyRewardEncounterProgress> raidEncounters;
    for (WeeklyRewardActivityRecord const* kill : GetActivitiesOfPeriod(uint8(WeeklyRewardChestThresholdType::Raid), currentPeriod))
    {
        WorldPackets::WeeklyRewards::WeeklyRewardEncounterProgress& encounter = raidEncounters.emplace_back();
        encounter.EncounterID = kill->EncounterId;
        encounter.DifficultyID = int16(kill->Level);
    }

    for (WeeklyRewardChestThresholdEntry const* threshold : sWeeklyRewardMgr->GetSeasonThresholds())
    {
        // the client lists a Concession row from the generated rewards (SMSG_WEEKLY_REWARDS_RESULT) only
        if (WeeklyRewardChestThresholdType(threshold->Type) == WeeklyRewardChestThresholdType::Concession)
            continue;

        std::vector<WeeklyRewardActivityRecord const*> activities = GetActivitiesOfPeriod(uint8(threshold->Type), currentPeriod);
        WorldPackets::WeeklyRewards::WeeklyRewardActivity& activity = progress.Activities.emplace_back();
        activity.ThresholdID = threshold->ID;
        activity.Progress = uint32(activities.size());
        activity.Unlocked = threshold->Threshold > 0 && activities.size() >= std::size_t(threshold->Threshold);
        if (activity.Unlocked)
        {
            WeeklyRewardActivityRecord const* source = activities[threshold->Threshold - 1];
            activity.ActivityTierID = source->ActivityTierId;
            activity.Level = uint32(std::max(source->Level, 0));
        }

        if (WeeklyRewardChestThresholdType(threshold->Type) == WeeklyRewardChestThresholdType::Raid)
            activity.Encounters = raidEncounters;
    }

    std::map<std::tuple<uint32, int32, uint8>, uint32> tierProgress;
    for (WeeklyRewardActivityRecord const& activity : _activities)
        if (activity.Period == currentPeriod && activity.ActivityTierId)
            ++tierProgress[{ activity.ActivityTierId, activity.Level, activity.ThresholdType }];

    for (auto const& [key, count] : tierProgress)
    {
        WorldPackets::WeeklyRewards::WeeklyRewardTierProgress& entry = progress.TierProgress.emplace_back();
        entry.ActivityTierID = std::get<0>(key);
        entry.Difficulty = std::get<1>(key);
        entry.NumPoints = count;
        entry.ThresholdType = std::get<2>(key);
    }

    _owner->SendDirectMessage(progress.Write());
}

void PlayerWeeklyRewards::SendRewards() const
{
    if (!HasUnclaimedRewards())
        return;

    WorldPackets::WeeklyRewards::WeeklyRewardsResult result;
    // the client takes the raid rows' text from the DisplaySeason with this season number
    if (DisplaySeasonEntry const* displaySeason = sDisplaySeasonStore.LookupEntry(_choices.front().DisplaySeasonId))
        result.SeasonNumber = displaySeason->Season;

    for (WeeklyRewardChoice const& choice : _choices)
    {
        auto slot = std::ranges::find(result.Slots, choice.ThresholdId, &WorldPackets::WeeklyRewards::WeeklyRewardSlot::ThresholdID);
        if (slot == result.Slots.end())
        {
            result.Slots.emplace_back().ThresholdID = choice.ThresholdId;
            slot = std::prev(result.Slots.end());
        }

        WorldPackets::WeeklyRewards::WeeklyReward& reward = slot->Rewards.emplace_back();
        reward.Type = uint32(choice.RewardType);
        reward.Quantity = choice.Quantity;
        if (choice.RewardType == WeeklyRewardType::Item)
        {
            reward.ItemDBID = choice.GetItemDBID();
            WorldPackets::Item::ItemInstance& item = reward.Item.emplace();
            item.ItemID = choice.RewardId;
            WorldPackets::Item::ItemBonuses& bonuses = item.ItemBonus.emplace();
            bonuses.Context = ItemContext(choice.Context);
            bonuses.BonusListIDs = choice.BonusListIDs;
        }
        else if (choice.RewardType == WeeklyRewardType::Currency)
            reward.CurrencyID = choice.RewardId;
    }

    _owner->SendDirectMessage(result.Write());
}

WeeklyRewardMgr* WeeklyRewardMgr::instance()
{
    static WeeklyRewardMgr instance;
    return &instance;
}

void WeeklyRewardMgr::LoadFromDB()
{
    uint32 oldMSTime = getMSTime();
    _seasonThresholds.clear();
    _dungeonLoot.clear();
    _encounterLoot.clear();
    _seasonRaids.clear();
    _seasonWorldTiers.clear();
    _finalDungeonEncounters.clear();
    _trackGroupByBonusList.clear();
    _trackRanks.clear();

    //                                                 0              1
    if (QueryResult result = WorldDatabase.Query("SELECT DisplaySeasonID, ThresholdID FROM weekly_reward_season_threshold ORDER BY DisplaySeasonID, ThresholdID"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 displaySeasonId = fields[0].GetUInt32();
            uint32 thresholdId = fields[1].GetUInt32();
            if (!sWeeklyRewardChestThresholdStore.LookupEntry(thresholdId))
            {
                TC_LOG_ERROR("sql.sql", "Table `weekly_reward_season_threshold` has DisplaySeason {} with ThresholdID {} that is not in WeeklyRewardChestThreshold.db2, skipped",
                    displaySeasonId, thresholdId);
                continue;
            }

            if (!sDisplaySeasonStore.LookupEntry(displaySeasonId))
            {
                TC_LOG_ERROR("sql.sql", "Table `weekly_reward_season_threshold` has DisplaySeasonID {} that is not in DisplaySeason.db2, skipped", displaySeasonId);
                continue;
            }

            _seasonThresholds[displaySeasonId].push_back(thresholdId);
        } while (result->NextRow());
    }

    //                                                 0              1
    if (QueryResult result = WorldDatabase.Query("SELECT DisplaySeasonID, MapID FROM weekly_reward_season_raid ORDER BY DisplaySeasonID, MapID"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 displaySeasonId = fields[0].GetUInt32();
            uint32 mapId = fields[1].GetUInt32();
            MapEntry const* map = sMapStore.LookupEntry(mapId);
            if (!map || !map->IsRaid())
            {
                TC_LOG_ERROR("sql.sql", "Table `weekly_reward_season_raid` has DisplaySeason {} with MapID {} that is no raid in Map.db2, skipped", displaySeasonId, mapId);
                continue;
            }

            _seasonRaids[displaySeasonId].push_back(mapId);
        } while (result->NextRow());
    }

    //                                                 0              1       2
    if (QueryResult result = WorldDatabase.Query("SELECT DisplaySeasonID, Source, ActivityTierID FROM weekly_reward_season_activity_tier"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 displaySeasonId = fields[0].GetUInt32();
            uint8 source = fields[1].GetUInt8();
            uint32 activityTierId = fields[2].GetUInt32();
            if (!sWeeklyRewardChestActivityTierStore.LookupEntry(activityTierId))
            {
                TC_LOG_ERROR("sql.sql", "Table `weekly_reward_season_activity_tier` has DisplaySeason {} source {} with ActivityTierID {} that is not in WeeklyRewardChestActivityTier.db2, skipped",
                    displaySeasonId, source, activityTierId);
                continue;
            }

            _seasonWorldTiers[displaySeasonId][source] = activityTierId;
        } while (result->NextRow());
    }

    // the Encounter Journal loot of every 5-player dungeon map
    std::unordered_map<uint32, std::vector<JournalEncounterItemEntry const*>> itemsByEncounter;
    for (JournalEncounterItemEntry const* encounterItem : sJournalEncounterItemStore)
        itemsByEncounter[encounterItem->JournalEncounterID].push_back(encounterItem);

    std::unordered_map<uint32, std::vector<JournalEncounterEntry const*>> encountersByInstance;
    for (JournalEncounterEntry const* journalEncounter : sJournalEncounterStore)
        encountersByInstance[journalEncounter->JournalInstanceID].push_back(journalEncounter);

    std::unordered_map<uint32, uint32> journalInstanceCount;
    for (JournalInstanceEntry const* journalInstance : sJournalInstanceStore)
        ++journalInstanceCount[journalInstance->MapID];

    for (JournalInstanceEntry const* journalInstance : sJournalInstanceStore)
    {
        MapEntry const* map = sMapStore.LookupEntry(journalInstance->MapID);
        if (!map || (map->InstanceType != MAP_INSTANCE && map->InstanceType != MAP_RAID))
            continue;

        std::vector<uint32>& loot = _dungeonLoot[map->ID];
        bool isRaid = map->IsRaid();
        JournalEncounterEntry const* lastEncounter = nullptr;
        for (JournalEncounterEntry const* journalEncounter : encountersByInstance[journalInstance->ID])
        {
            if (journalEncounter->DungeonEncounterID)
                if (DungeonEncounterEntry const* dungeonEncounter = sDungeonEncounterStore.LookupEntry(journalEncounter->DungeonEncounterID))
                    if (uint32(dungeonEncounter->MapID) == map->ID && (!lastEncounter || journalEncounter->OrderIndex > lastEncounter->OrderIndex))
                        lastEncounter = journalEncounter;

            for (JournalEncounterItemEntry const* encounterItem : itemsByEncounter[journalEncounter->ID])
            {
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(encounterItem->ItemID);
                if (!proto || proto->GetInventoryType() == INVTYPE_NON_EQUIP)
                    continue;

                if (proto->GetClass() != ITEM_CLASS_WEAPON && proto->GetClass() != ITEM_CLASS_ARMOR)
                    continue;

                if (journalEncounter->DungeonEncounterID)
                {
                    std::vector<uint32>& encounterLoot = _encounterLoot[journalEncounter->DungeonEncounterID];
                    if (std::ranges::find(encounterLoot, encounterItem->ItemID) == encounterLoot.end())
                        encounterLoot.push_back(encounterItem->ItemID);
                }

                if (!isRaid && std::ranges::find(loot, encounterItem->ItemID) == loot.end())
                    loot.push_back(encounterItem->ItemID);
            }
        }

        if (!isRaid && lastEncounter && journalInstanceCount[map->ID] == 1)
            _finalDungeonEncounters[map->ID] = lastEncounter->DungeonEncounterID;
    }

    std::erase_if(_dungeonLoot, [](auto const& entry) { return entry.second.empty(); });

    // upgrade tracks: the ranks of an ItemBonusListGroup in SequenceValue order
    std::unordered_map<uint32, std::vector<ItemBonusListGroupEntryEntry const*>> groupEntries;
    for (ItemBonusListGroupEntryEntry const* groupEntry : sItemBonusListGroupEntryStore)
        if (groupEntry->ItemBonusListID && groupEntry->SequenceValue > 0)
            groupEntries[groupEntry->ItemBonusListGroupID].push_back(groupEntry);

    for (auto& [groupId, entries] : groupEntries)
    {
        std::ranges::sort(entries, {}, &ItemBonusListGroupEntryEntry::SequenceValue);
        std::vector<int32>& ranks = _trackRanks[groupId];
        for (ItemBonusListGroupEntryEntry const* groupEntry : entries)
        {
            ranks.push_back(groupEntry->ItemBonusListID);
            _trackGroupByBonusList.emplace(groupEntry->ItemBonusListID, groupId);
        }
    }

    std::vector<std::string> thresholds;
    for (WeeklyRewardChestThresholdEntry const* threshold : GetSeasonThresholds())
        thresholds.push_back(Trinity::StringFormat("{} (type {} threshold {} slot {})", threshold->ID, int32(threshold->Type), threshold->Threshold, threshold->SlotIndex));

    std::vector<std::string> tiers;
    for (int32 difficultyId : { DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC, DIFFICULTY_MYTHIC_KEYSTONE })
    {
        uint32 tierId = GetActivityTierId(difficultyId);
        tiers.push_back(Trinity::StringFormat("difficulty {} -> tier {} (item level {} at level 0, {} at level 2, {} at level 10)", difficultyId, tierId,
            GetRewardItemLevel(tierId, 0), GetRewardItemLevel(tierId, 2), GetRewardItemLevel(tierId, 10)));
    }

    std::vector<std::string> worldTiers;
    for (WeeklyRewardWorldSource source : { WeeklyRewardWorldSource::Delve, WeeklyRewardWorldSource::PreyNormal, WeeklyRewardWorldSource::PreyHard, WeeklyRewardWorldSource::PreyNightmare })
        if (uint32 tierId = GetWorldActivityTierId(source))
            worldTiers.push_back(Trinity::StringFormat("world source {} -> tier {} (item level {} at level 1, {} at level 8)", uint32(source), tierId,
                GetRewardItemLevel(tierId, 1), GetRewardItemLevel(tierId, 8)));

    auto raids = _seasonRaids.find(GetDisplaySeasonId());
    TC_LOG_INFO("server.loading", ">> WeeklyRewards: DisplaySeason {} slots {}; {}; {}; raids [{}]; Encounter Journal loot of {} dungeon maps ({} with a final encounter), {} bosses in {} ms",
        GetDisplaySeasonId(), thresholds.empty() ? std::string("none") : fmt::format("{}", fmt::join(thresholds, ", ")), fmt::join(tiers, ", "),
        fmt::join(worldTiers, ", "), raids != _seasonRaids.end() ? fmt::format("{}", fmt::join(raids->second, " ")) : std::string(),
        _dungeonLoot.size(), _finalDungeonEncounters.size(), _encounterLoot.size(), GetMSTimeDiffToNow(oldMSTime));
}

std::vector<WeeklyRewardChestThresholdEntry const*> WeeklyRewardMgr::GetSeasonThresholds() const
{
    std::vector<WeeklyRewardChestThresholdEntry const*> thresholds;
    auto itr = _seasonThresholds.find(GetDisplaySeasonId());
    if (itr == _seasonThresholds.end())
        return thresholds;

    for (uint32 thresholdId : itr->second)
        if (WeeklyRewardChestThresholdEntry const* threshold = sWeeklyRewardChestThresholdStore.LookupEntry(thresholdId))
            thresholds.push_back(threshold);

    std::ranges::sort(thresholds, [](WeeklyRewardChestThresholdEntry const* a, WeeklyRewardChestThresholdEntry const* b)
    {
        if (a->Type != b->Type)
            return a->Type < b->Type;
        return a->SlotIndex < b->SlotIndex;
    });
    return thresholds;
}

std::vector<WeeklyRewardChestThresholdEntry const*> WeeklyRewardMgr::GetSeasonThresholds(uint8 type) const
{
    std::vector<WeeklyRewardChestThresholdEntry const*> thresholds = GetSeasonThresholds();
    std::erase_if(thresholds, [type](WeeklyRewardChestThresholdEntry const* threshold) { return uint8(threshold->Type) != type; });
    return thresholds;
}

uint32 WeeklyRewardMgr::GetActivityTierId(int32 difficultyId) const
{
    MythicPlusSeasonEntry const* season = sMythicPlusMgr->GetSeason();
    if (!season)
        return 0;

    for (MythicPlusSeasonRewardLevelsEntry const* rewardLevel : sMythicPlusSeasonRewardLevelsStore)
    {
        if (rewardLevel->MythicPlusSeasonID != season->ID)
            continue;

        if (WeeklyRewardChestActivityTierEntry const* tier = sWeeklyRewardChestActivityTierStore.LookupEntry(rewardLevel->ActivityTierID))
            if (tier->DifficultyID == difficultyId)
                return tier->ID;
    }

    return 0;
}

int32 WeeklyRewardMgr::GetActivityTierDifficulty(uint32 activityTierId) const
{
    WeeklyRewardChestActivityTierEntry const* tier = sWeeklyRewardChestActivityTierStore.LookupEntry(activityTierId);
    return tier ? tier->DifficultyID : 0;
}

int32 WeeklyRewardMgr::GetRewardItemLevel(uint32 activityTierId, int32 level) const
{
    MythicPlusSeasonEntry const* season = sMythicPlusMgr->GetSeason();
    if (!season)
        return 0;

    MythicPlusSeasonRewardLevelsEntry const* selected = nullptr;
    MythicPlusSeasonRewardLevelsEntry const* lowest = nullptr;
    for (MythicPlusSeasonRewardLevelsEntry const* rewardLevel : sMythicPlusSeasonRewardLevelsStore)
    {
        if (rewardLevel->MythicPlusSeasonID != season->ID || rewardLevel->ActivityTierID != int32(activityTierId))
            continue;

        if (!lowest || rewardLevel->Level < lowest->Level)
            lowest = rewardLevel;

        if (rewardLevel->Level <= level && (!selected || rewardLevel->Level > selected->Level))
            selected = rewardLevel;
    }

    if (!selected)
        selected = lowest;

    return selected ? selected->ItemLevel : 0;
}

int32 WeeklyRewardMgr::GetActivityRank(WeeklyRewardActivityRecord const& activity) const
{
    switch (WeeklyRewardChestThresholdType(activity.ThresholdType))
    {
        case WeeklyRewardChestThresholdType::Raid:
            return GetRaidDifficultyOrder(activity.Level) * 10 + GetRaidLootTier(activity.EncounterId);
        case WeeklyRewardChestThresholdType::World:
            return GetRewardItemLevel(activity.ActivityTierId, activity.Level) * 100 + activity.Level;
        default:
            break;
    }

    switch (GetActivityTierDifficulty(activity.ActivityTierId))
    {
        case DIFFICULTY_MYTHIC_KEYSTONE:
            return 1 + std::max(activity.Level, 1);
        case DIFFICULTY_MYTHIC:
            return 1;
        default:
            return 0;
    }
}

uint32 WeeklyRewardMgr::GetCurrentPeriod() const
{
    return sMythicPlusMgr->GetWeekNumber();
}

uint32 WeeklyRewardMgr::GetPeriodSinceOrigin() const
{
    time_t origin = 1135695600;
    if (Cfg_RegionsEntry const* region = sCfgRegionsStore.LookupEntry(sRealmList->GetCurrentRealmId().Region))
        origin = region->ChallengeOrigin;

    time_t now = GameTime::GetGameTime();
    return now > origin ? uint32((now - origin) / WEEK) : 0;
}

uint32 WeeklyRewardMgr::GetDisplaySeasonId() const
{
    DisplaySeasonEntry const* displaySeason = sMythicPlusMgr->GetDisplaySeason();
    return displaySeason ? displaySeason->ID : 0;
}

std::vector<uint32> const* WeeklyRewardMgr::GetDungeonLoot(uint32 mapId) const
{
    auto itr = _dungeonLoot.find(mapId);
    return itr != _dungeonLoot.end() ? &itr->second : nullptr;
}

std::vector<uint32> const* WeeklyRewardMgr::GetEncounterLoot(uint32 dungeonEncounterId) const
{
    auto itr = _encounterLoot.find(dungeonEncounterId);
    return itr != _encounterLoot.end() ? &itr->second : nullptr;
}

std::vector<uint32> WeeklyRewardMgr::GetSeasonDungeonLoot() const
{
    std::vector<uint32> loot;
    for (int32 mapChallengeModeId : sMythicPlusMgr->GetSeasonMaps())
        if (MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId))
            if (std::vector<uint32> const* mapLoot = GetDungeonLoot(challengeMode->MapID))
                for (uint32 itemId : *mapLoot)
                    if (std::ranges::find(loot, itemId) == loot.end())
                        loot.push_back(itemId);

    return loot;
}

int32 WeeklyRewardMgr::GetRaidLootTier(uint32 dungeonEncounterId)
{
    DungeonEncounterEntry const* dungeonEncounter = sDungeonEncounterStore.LookupEntry(dungeonEncounterId);
    if (!dungeonEncounter)
        return 1;

    return std::clamp(dungeonEncounter->Unknown1115, 1, 4);
}

uint32 WeeklyRewardMgr::GetWorldActivityTierId(WeeklyRewardWorldSource source) const
{
    auto season = _seasonWorldTiers.find(GetDisplaySeasonId());
    if (season == _seasonWorldTiers.end())
        return 0;

    auto itr = season->second.find(uint8(source));
    return itr != season->second.end() ? itr->second : 0;
}

bool WeeklyRewardMgr::IsSeasonRaid(uint32 mapId) const
{
    auto itr = _seasonRaids.find(GetDisplaySeasonId());
    return itr != _seasonRaids.end() && std::ranges::find(itr->second, mapId) != itr->second.end();
}

WeeklyRewardChestThresholdEntry const* WeeklyRewardMgr::GetConcessionThreshold() const
{
    for (WeeklyRewardChestThresholdEntry const* threshold : GetSeasonThresholds(uint8(WeeklyRewardChestThresholdType::Concession)))
        if (threshold->SlotIndex == 0)
            return threshold;

    return nullptr;
}

uint32 WeeklyRewardMgr::GetFinalDungeonEncounter(uint32 mapId) const
{
    auto itr = _finalDungeonEncounters.find(mapId);
    return itr != _finalDungeonEncounters.end() ? itr->second : 0;
}

bool WeeklyRewardMgr::CanEarnCredit(Player const* player) const
{
    return IsEnabled() && player->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
}

std::vector<int32> WeeklyRewardMgr::SelectTrackRankForItemLevel(ItemTemplate const* proto, std::vector<int32> const& bonusListIDs, uint32 playerLevel, int32 itemLevel) const
{
    Optional<std::size_t> trackIndex;
    std::vector<uint32> groups;
    for (std::size_t i = 0; i < bonusListIDs.size(); ++i)
    {
        auto group = _trackGroupByBonusList.find(bonusListIDs[i]);
        if (group == _trackGroupByBonusList.end())
            continue;

        trackIndex = i;
        groups.push_back(group->second);
        break;
    }

    for (uint32 groupId : GetItemTrackGroups(proto->GetId()))
        if (std::ranges::find(groups, groupId) == groups.end())
            groups.push_back(groupId);

    std::vector<int32> best;
    std::size_t bestRank = std::numeric_limits<std::size_t>::max();
    for (uint32 groupId : groups)
    {
        std::vector<int32> const& ranks = _trackRanks.at(groupId);
        for (std::size_t rank = 0; rank < ranks.size() && rank < bestRank; ++rank)
        {
            std::vector<int32> ranked = bonusListIDs;
            if (trackIndex)
                ranked[*trackIndex] = ranks[rank];
            else
                ranked.push_back(ranks[rank]);

            if (int32(ComputeItemLevel(proto, ranked, playerLevel)) == itemLevel)
            {
                best = std::move(ranked);
                bestRank = rank;
                break;
            }
        }
    }

    return best;
}

std::vector<uint32> WeeklyRewardMgr::GetItemTrackGroups(uint32 itemId) const
{
    // the bonus trees with the active season's overrides (ChallengeModeItemBonusOverride), probed with the item contexts
    // of dungeon, Mythic+ and raid loot
    std::vector<ItemBonusMgr::ItemBonusGenerationParams> probes;
    for (ItemContext context : { ItemContext::Dungeon_Normal, ItemContext::Dungeon_Heroic, ItemContext::Dungeon_Mythic, ItemContext::Dungeon_Heroic_Jackpot,
        ItemContext::Dungeon_Mythic_Jackpot, ItemContext::Raid_Raid_Finder, ItemContext::Raid_Normal, ItemContext::Raid_Heroic, ItemContext::Raid_Mythic })
        probes.emplace_back(context);
    for (int32 keystoneLevel : { 2, 4, 7, 10, 12 })
    {
        probes.emplace_back(ItemContext::MythicPlus_End_of_Run, keystoneLevel);
        probes.emplace_back(ItemContext::MythicPlus_Jackpot, keystoneLevel);
    }

    std::vector<uint32> groups;
    for (ItemBonusMgr::ItemBonusGenerationParams const& params : probes)
        for (int32 bonusListId : ItemBonusMgr::GetBonusListsForItem(itemId, params))
            if (auto group = _trackGroupByBonusList.find(bonusListId); group != _trackGroupByBonusList.end())
                if (std::ranges::find(groups, group->second) == groups.end())
                    groups.push_back(group->second);

    std::ranges::sort(groups);
    return groups;
}

std::vector<int32> WeeklyRewardMgr::SelectTrackRank(std::vector<int32> const& bonusListIDs, uint32 rank) const
{
    for (std::size_t i = 0; i < bonusListIDs.size(); ++i)
    {
        auto group = _trackGroupByBonusList.find(bonusListIDs[i]);
        if (group == _trackGroupByBonusList.end())
            continue;

        std::vector<int32> const& ranks = _trackRanks.at(group->second);
        if (!rank || ranks.empty())
            return {};

        std::vector<int32> ranked = bonusListIDs;
        ranked[i] = ranks[std::min<std::size_t>(rank, ranks.size()) - 1];
        return ranked;
    }

    return {};
}

bool WeeklyRewardMgr::OnDungeonEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter, bool allBossesDone)
{
    Difficulty difficulty = map->GetDifficultyID();
    if (difficulty != DIFFICULTY_HEROIC && difficulty != DIFFICULTY_MYTHIC)
        return false;

    MapEntry const* mapEntry = map->GetEntry();
    if (!mapEntry || mapEntry->InstanceType != MAP_INSTANCE || mapEntry->ExpansionID != CURRENT_EXPANSION)
        return false;

    uint32 finalEncounter = GetFinalDungeonEncounter(map->GetId());
    if (!allBossesDone && (!finalEncounter || dungeonEncounter->ID != finalEncounter))
        return false;

    uint32 activityTierId = GetActivityTierId(difficulty);
    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: map {} instance {} difficulty {} completed (DungeonEncounter {}, final {}, all bosses done {}): activity tier {}",
        map->GetId(), map->GetInstanceId(), uint32(difficulty), dungeonEncounter->ID, finalEncounter, allBossesDone ? 1 : 0, activityTierId);

    if (!activityTierId)
        return true;

    map->DoOnPlayers([&](Player* player)
    {
        if (!CanEarnCredit(player))
        {
            TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} (level {}) earns no vault credit", player->GetName(), player->GetLevel());
            return;
        }

        player->GetWeeklyRewards()->AddActivity(WeeklyRewardChestThresholdType::Activities, activityTierId, 0, map->GetId(), 0);
    });
    return true;
}

void WeeklyRewardMgr::OnKeystoneCompleted(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level)
{
    if (!sMythicPlusMgr->IsSeasonMap(challengeMode->ID))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: keystone {} is not a season dungeon, no vault credit", challengeMode->ID);
        return;
    }

    if (!CanEarnCredit(player))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} (level {}) earns no vault credit", player->GetName(), player->GetLevel());
        return;
    }

    if (uint32 activityTierId = GetActivityTierId(DIFFICULTY_MYTHIC_KEYSTONE))
        player->GetWeeklyRewards()->AddActivity(WeeklyRewardChestThresholdType::Activities, activityTierId, int32(level), challengeMode->MapID, 0);
}

void WeeklyRewardMgr::OnRaidEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter)
{
    if (!IsSeasonRaid(map->GetId()))
        return;

    Difficulty difficulty = map->GetDifficultyID();
    map->DoOnPlayers([&](Player* player)
    {
        CreditRaidEncounter(player, dungeonEncounter, difficulty);
    });
}

bool WeeklyRewardMgr::CreditRaidEncounter(Player* player, DungeonEncounterEntry const* dungeonEncounter, Difficulty difficulty)
{
    if (!IsSeasonRaid(dungeonEncounter->MapID) || !GetRaidDifficultyOrder(difficulty))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: DungeonEncounter {} (map {}) on difficulty {} is no season raid kill, no vault credit",
            dungeonEncounter->ID, dungeonEncounter->MapID, int32(difficulty));
        return false;
    }

    if (!CanEarnCredit(player))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} (level {}) earns no vault credit", player->GetName(), player->GetLevel());
        return false;
    }

    player->GetWeeklyRewards()->AddRaidEncounter(dungeonEncounter->ID, dungeonEncounter->MapID, difficulty);
    return true;
}

void WeeklyRewardMgr::OnDelveCompleted(InstanceMap* map, uint32 tier)
{
    TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: delve map {} instance {} completed at tier {}", map->GetId(), map->GetInstanceId(), tier);
    map->DoOnPlayers([&](Player* player)
    {
        CreditWorldActivity(player, WeeklyRewardWorldSource::Delve, int32(tier), map->GetId());
    });
}

bool WeeklyRewardMgr::CreditWorldActivity(Player* player, WeeklyRewardWorldSource source, int32 level, uint32 mapId)
{
    uint32 activityTierId = GetWorldActivityTierId(source);
    if (!activityTierId)
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: world source {} has no activity tier in DisplaySeason {}, no vault credit", uint32(source), GetDisplaySeasonId());
        return false;
    }

    if (!CanEarnCredit(player))
    {
        TC_LOG_INFO("server.weeklyrewards", "WeeklyRewards: {} (level {}) earns no vault credit", player->GetName(), player->GetLevel());
        return false;
    }

    player->GetWeeklyRewards()->AddActivity(WeeklyRewardChestThresholdType::World, activityTierId, level, mapId, 0);
    return true;
}
