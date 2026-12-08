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

#ifndef TRINITYCORE_WEEKLY_REWARDS_H
#define TRINITYCORE_WEEKLY_REWARDS_H

#include "Define.h"
#include "DatabaseEnvFwd.h"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class InstanceMap;
class Player;
struct DungeonEncounterEntry;
struct ItemTemplate;
struct MapChallengeModeEntry;
struct WeeklyRewardChestThresholdEntry;
enum class ItemContext : uint8;
enum Difficulty : int16;

enum class WeeklyRewardChestThresholdType : uint8
{
    Activities  = 1,
    RankedPvP   = 2,
    Raid        = 3,
    AlsoReceive = 4,
    Concession  = 5,
    World       = 6
};

enum class WeeklyRewardClaimResult : uint8
{
    Success          = 0,
    InvalidThreshold = 1,
    PlayerNotFound   = 2,
    InvalidSlot      = 3,
    TooManyItems     = 4,
    DbError          = 5,
    LockFailure      = 6,
    CountExceeded    = 7
};

enum class WeeklyRewardType : uint8
{
    None     = 0,
    Item     = 1,
    Currency = 2,
    Quest    = 3
};

// the source of a World row activity (weekly_reward_season_activity_tier.Source)
enum class WeeklyRewardWorldSource : uint8
{
    Delve         = 1,
    PreyNormal    = 2,
    PreyHard      = 3,
    PreyNightmare = 4
};

// one completed activity toward the vault (character_weekly_reward_progress)
struct WeeklyRewardActivityRecord
{
    uint32 RunId = 0;
    uint32 Period = 0;
    uint32 DisplaySeasonId = 0;
    uint8 ThresholdType = 0;
    uint32 ActivityTierId = 0;
    int32 Level = 0;
    uint32 MapId = 0;
    uint32 EncounterId = 0;
    int64 CompletionTime = 0;
};

// one generated reward of a vault slot (character_weekly_reward_choice)
struct WeeklyRewardChoice
{
    uint32 ThresholdId = 0;
    uint8 RewardIndex = 0;
    uint32 Period = 0;
    uint32 DisplaySeasonId = 0;
    uint32 ActivityTierId = 0;
    int32 Level = 0;
    uint32 MapId = 0;
    WeeklyRewardType RewardType = WeeklyRewardType::Item;
    uint32 RewardId = 0;
    uint32 Quantity = 1;
    uint8 Context = 0;
    std::vector<int32> BonusListIDs;
    uint32 ItemLevel = 0;
    int64 GeneratedTime = 0;
    bool Claimed = false;

    uint64 GetItemDBID() const { return (uint64(ThresholdId) << 8) | RewardIndex; }
};

/**
 * A character's Great Vault: the activities completed this week and the rewards generated from an earlier week.
 *
 * A vault slot (WeeklyRewardChestThreshold row of the active season) unlocks when the week holds Threshold activities
 * of its Type; its level is the Threshold-th best of them (keystone level, Mythic below +2, Heroic below Mythic). The
 * weekly generation turns the unlocked slots of the last played week into one item each, from the loot of the dungeon
 * that set the slot's level, at the MythicPlusSeasonRewardLevels item level of the slot; the character may claim one.
 */
class TC_GAME_API PlayerWeeklyRewards
{
public:
    explicit PlayerWeeklyRewards(Player* owner) : _owner(owner) { }

    void LoadFromDB(PreparedQueryResult progress, PreparedQueryResult choices);
    // generates the rewards of a week that ended while the character was offline, sets the available-rewards field
    void OnLogin();

    void AddActivity(WeeklyRewardChestThresholdType type, uint32 activityTierId, int32 level, uint32 mapId, uint32 encounterId);
    // a raid boss kill: each DungeonEncounter counts once per week, at the best difficulty it was killed on
    void AddRaidEncounter(uint32 dungeonEncounterId, uint32 mapId, Difficulty difficulty);

    // the weekly generation: the activities of the weeks before the current one (all of them with includeCurrentWeek)
    // become the rewards; returns the number of slots generated
    uint32 GenerateRewards(bool includeCurrentWeek);

    WeeklyRewardClaimResult Claim(uint32 thresholdId);

    bool HasGeneratedRewards() const { return !_choices.empty(); }
    bool HasUnclaimedRewards() const;

    void SendProgress() const;
    void SendRewards() const;

    std::vector<WeeklyRewardActivityRecord> const& GetActivities() const { return _activities; }
    std::vector<WeeklyRewardChoice> const& GetChoices() const { return _choices; }

    // the slots of a threshold type for a set of activities: the threshold-th best activity of each unlocked slot
    static std::vector<WeeklyRewardActivityRecord const*> SortActivities(std::vector<WeeklyRewardActivityRecord const*> activities);

private:
    void UpdateAvailableRewardsField();
    std::vector<WeeklyRewardActivityRecord const*> GetActivitiesOfPeriod(uint8 type, uint32 period) const;
    bool GenerateSlotReward(WeeklyRewardChestThresholdEntry const* threshold, WeeklyRewardActivityRecord const* source, std::size_t activityCount,
        std::unordered_set<uint32>& usedItems, WeeklyRewardChoice& choice) const;

    Player* _owner;
    std::vector<WeeklyRewardActivityRecord> _activities;
    std::vector<WeeklyRewardChoice> _choices;
    uint32 _nextRunId = 1;
};

class TC_GAME_API WeeklyRewardMgr
{
public:
    static WeeklyRewardMgr* instance();

    void LoadFromDB();

    bool IsEnabled() const { return !GetSeasonThresholds().empty(); }

    // WeeklyRewardChestThreshold rows of the active DisplaySeason, by type then slot index
    std::vector<WeeklyRewardChestThresholdEntry const*> GetSeasonThresholds() const;
    std::vector<WeeklyRewardChestThresholdEntry const*> GetSeasonThresholds(uint8 type) const;

    // the WeeklyRewardChestActivityTier of a dungeon difficulty in the active Mythic+ season (MythicPlusSeasonRewardLevels rows)
    uint32 GetActivityTierId(int32 difficultyId) const;
    int32 GetActivityTierDifficulty(uint32 activityTierId) const;
    // the vault item level of an activity tier and level: the MythicPlusSeasonRewardLevels row of the highest level up to it
    int32 GetRewardItemLevel(uint32 activityTierId, int32 level) const;
    // the order of activities within a week: dungeons Heroic, then Mythic, then Mythic Keystone by level; raid kills by
    // difficulty (LFR, Normal, Heroic, Mythic) then by the boss's loot tier; world activities by their vault item level
    int32 GetActivityRank(WeeklyRewardActivityRecord const& activity) const;

    uint32 GetCurrentPeriod() const;
    uint32 GetPeriodSinceOrigin() const;
    uint32 GetDisplaySeasonId() const;

    // the equippable Encounter Journal loot of the dungeon on a map
    std::vector<uint32> const* GetDungeonLoot(uint32 mapId) const;
    // the equippable Encounter Journal loot of one boss (DungeonEncounter ID)
    std::vector<uint32> const* GetEncounterLoot(uint32 dungeonEncounterId) const;
    // the Encounter Journal loot of the active Mythic+ season's dungeons (MapChallengeMode pool), the World row's item pool
    std::vector<uint32> GetSeasonDungeonLoot() const;
    // the raid loot tier of a boss: DungeonEncounter.db2 field Unknown1115, 1 early, 2 mid, 3 late, 4 final
    static int32 GetRaidLootTier(uint32 dungeonEncounterId);
    // the WeeklyRewardChestActivityTier of a World row source in the active DisplaySeason
    uint32 GetWorldActivityTierId(WeeklyRewardWorldSource source) const;
    bool IsSeasonRaid(uint32 mapId) const;
    // the Great Vault's alternative to the slot items (WeeklyRewardChestThreshold Type 5 Concession row of the season)
    WeeklyRewardChestThresholdEntry const* GetConcessionThreshold() const;

    // true when the instance counted as a completed dungeon; the instance gives that credit once
    bool OnDungeonEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter, bool allBossesDone);
    // a raid boss killed (InstanceScript::SetBossState DONE): every player of the instance gets the kill
    void OnRaidEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter);
    // one player's raid kill credit; false when the map is no season raid or the difficulty no raid difficulty
    bool CreditRaidEncounter(Player* player, DungeonEncounterEntry const* dungeonEncounter, Difficulty difficulty);
    // a delve completed at a tier (1-based): every player of the instance gets a World row activity
    void OnDelveCompleted(InstanceMap* map, uint32 tier);
    // one player's World row credit (a delve tier, a Prey hunt level); false without an activity tier for the source
    bool CreditWorldActivity(Player* player, WeeklyRewardWorldSource source, int32 level, uint32 mapId);

    // the bonus lists with the item's upgrade track rank replaced by the rank that gives the item level; empty when no rank does.
    // The ranks of every track the item's bonus trees give in the active season are searched; of the ranks that give the item level, the lowest
    // rank wins (292 is Champion rank 1, not Veteran rank 5).
    std::vector<int32> SelectTrackRankForItemLevel(ItemTemplate const* proto, std::vector<int32> const& bonusListIDs, uint32 playerLevel, int32 itemLevel) const;
    // the bonus lists with the item's upgrade track bonus list replaced by rank (1-based) of the same track; empty without a track
    std::vector<int32> SelectTrackRank(std::vector<int32> const& bonusListIDs, uint32 rank) const;
    void OnKeystoneCompleted(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level);
    // the DungeonEncounter ID that completes the dungeon map; 0 when none is known
    uint32 GetFinalDungeonEncounter(uint32 mapId) const;

private:
    WeeklyRewardMgr() = default;

    bool CanEarnCredit(Player const* player) const;
    // the upgrade tracks (ItemBonusListGroupIDs) the item's bonus trees give in the active season
    std::vector<uint32> GetItemTrackGroups(uint32 itemId) const;

    std::unordered_map<uint32, std::vector<uint32>> _seasonThresholds;   // DisplaySeason ID -> WeeklyRewardChestThreshold IDs
    std::unordered_map<uint32, std::vector<uint32>> _dungeonLoot;        // map -> item ids
    std::unordered_map<uint32, std::vector<uint32>> _encounterLoot;      // DungeonEncounter ID -> item ids
    std::unordered_map<uint32, std::vector<uint32>> _seasonRaids;        // DisplaySeason ID -> raid map IDs
    std::unordered_map<uint32, std::unordered_map<uint8, uint32>> _seasonWorldTiers; // DisplaySeason ID -> source -> activity tier
    std::unordered_map<uint32, uint32> _finalDungeonEncounters;          // map -> DungeonEncounter ID
    std::unordered_map<int32, uint32> _trackGroupByBonusList;            // ItemBonusListID -> ItemBonusListGroupID
    std::unordered_map<uint32, std::vector<int32>> _trackRanks;          // ItemBonusListGroupID -> ItemBonusListIDs by SequenceValue
};

#define sWeeklyRewardMgr WeeklyRewardMgr::instance()

#endif // TRINITYCORE_WEEKLY_REWARDS_H
