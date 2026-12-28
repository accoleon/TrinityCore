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

#ifndef TRINITYCORE_MYTHIC_PLUS_MGR_H
#define TRINITYCORE_MYTHIC_PLUS_MGR_H

#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "MythicPlusPacketsCommon.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <array>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class Item;
class Player;
struct DisplaySeasonEntry;
struct MapChallengeModeEntry;
struct MythicPlusSeasonEntry;

static constexpr uint32 MYTHIC_KEYSTONE_ITEM_ID = 180653;
static constexpr std::size_t MAX_KEYSTONE_AFFIXES = 4;

// Lindormi's Guidance (KeystoneAffix 165): on keystones of level KEYSTONE_LINDORMIS_GUIDANCE_MIN_LEVEL to
// KEYSTONE_LINDORMIS_GUIDANCE_MAX_LEVEL of a season that tracks it; a death costs no time and it adds no score
static constexpr int32 KEYSTONE_AFFIX_LINDORMIS_GUIDANCE = 165;
static constexpr uint32 KEYSTONE_LINDORMIS_GUIDANCE_MIN_LEVEL = 2;
static constexpr uint32 KEYSTONE_LINDORMIS_GUIDANCE_MAX_LEVEL = 5;

using KeystoneAffixes = std::array<int32, MAX_KEYSTONE_AFFIXES>;

// Mythic+ rating. A run's base is MYTHIC_PLUS_SCORE_BASE + MYTHIC_PLUS_SCORE_PER_LEVEL per keystone level
// + MYTHIC_PLUS_SCORE_PER_AFFIX_LEVEL per MythicPlus.AffixLevels breakpoint at or below the level. A timed run adds a time bonus
// rising linearly from 0 (finished on the timer) to MYTHIC_PLUS_SCORE_TIME_BONUS (MYTHIC_PLUS_SCORE_TIME_BONUS_FRACTION of the
// timer left). An over-time run loses MYTHIC_PLUS_SCORE_OVER_TIME_PENALTY plus the same slope for the time over (base - 15 just
// over the timer, base - 30 at 40% over) and scores 0 beyond MYTHIC_PLUS_SCORE_OVER_TIME_FRACTION of the timer over.
// A dungeon's score is the best run score of the season; the rating is the sum over the season pool.
static constexpr float MYTHIC_PLUS_SCORE_BASE                = 125.0f;
static constexpr float MYTHIC_PLUS_SCORE_PER_LEVEL           = 15.0f;
static constexpr float MYTHIC_PLUS_SCORE_PER_AFFIX_LEVEL     = 15.0f;
static constexpr float MYTHIC_PLUS_SCORE_TIME_BONUS          = 15.0f;
static constexpr float MYTHIC_PLUS_SCORE_TIME_BONUS_FRACTION = 0.4f;
static constexpr float MYTHIC_PLUS_SCORE_OVER_TIME_PENALTY   = 15.0f;
static constexpr float MYTHIC_PLUS_SCORE_OVER_TIME_FRACTION  = 0.4f;

// End-of-run loot: one item, one more for a timed run, each to a random party member
static constexpr uint32 MYTHIC_PLUS_END_OF_RUN_ITEMS       = 1;
static constexpr uint32 MYTHIC_PLUS_END_OF_RUN_TIMED_ITEMS = 1;

// a player's best run of one season pool dungeon and its score
struct MythicPlusScoredRun
{
    WorldPackets::MythicPlus::MythicPlusRun Run;
    float Score = 0.0f;
};

// one end-of-run item
struct MythicPlusLootResult
{
    ObjectGuid PlayerGuid;
    std::string PlayerName;
    uint32 ItemId = 0;
    std::vector<int32> BonusListIDs;
    uint32 ItemLevel = 0;
    bool Mailed = false;
};

// the chest that holds the end-of-run loot of a dungeon (world.mythic_plus_end_chest)
struct MythicPlusEndChest
{
    uint32 GameObjectId = 0;
    std::optional<Position> Pos;    // without one the chest stands beside the final boss
};

// the wall that closes a dungeon's start area during a run's countdown (world.mythic_plus_start_door)
struct MythicPlusStartDoor
{
    uint32 GameObjectId = 0;
    Position Pos;
};

/**
 * The active Mythic+ season as the client sees it: the season pool (MythicPlusSeasonTrackedMap rows of the active
 * DisplaySeason), the season's affixes (MythicPlusSeasonTrackedAffix rows of the same DisplaySeason) and the affixes
 * of the current week.
 *
 * The week's four affixes fill the keystone affix slots in order; slot N is active on a keystone of level
 * MythicPlus.AffixLevels[N] or higher:
 *   slot 1 - one of the season's rotating affixes (the tracked affixes other than Tyrannical, Fortified, the
 *            highest-BonusRating affix and the BonusRating 0 affixes), one per week in DB2 order
 *   slot 2, 3 - Tyrannical and Fortified, their order swapping every week
 *   slot 4 - the season's highest-BonusRating affix, which replaces slot 1 on a keystone that reaches it
 * Lindormi's Guidance, when the season tracks it, follows the level affixes on keystones of level 2 to 5.
 * The week number is the weekly quest reset counted in whole weeks since the epoch, so the rotation advances at
 * the weekly reset without a restart. MythicPlus.Affixes replaces the rotation with a fixed list.
 */
class TC_GAME_API MythicPlusMgr
{
public:
    static MythicPlusMgr* instance();

    void Initialize();
    // the keystone runs' database callbacks (World::Update, after the maps): they outlive the run that queued them
    void ProcessAsyncCallbacks();
    QueryCallbackProcessor& GetQueryProcessor() { return _queryCallbacks; }
    AsyncCallbackProcessor<TransactionCallback>& GetTransactionProcessor() { return _transactionCallbacks; }

    bool IsActive() const;
    MythicPlusSeasonEntry const* GetSeason() const;
    DisplaySeasonEntry const* GetDisplaySeason() const;
    // the season number the Mythic+ run packets carry (DisplaySeason.db2 Season)
    int32 GetSeasonNumber() const;

    std::vector<int32> const& GetSeasonMaps() const { return _seasonMaps; }
    bool IsSeasonMap(int32 mapChallengeModeId) const;
    std::vector<int32> const& GetSeasonAffixes() const { return _seasonAffixes; }

    uint32 GetWeekNumber() const;
    KeystoneAffixes GetWeeklyAffixes() const;
    KeystoneAffixes GetKeystoneAffixes(uint32 keystoneLevel) const;
    std::array<uint32, MAX_KEYSTONE_AFFIXES> const& GetAffixLevels() const { return _affixLevels; }
    // the season's highest-BonusRating affix (weekly slot 4)
    int32 GetFinalAffix() const { return _finalAffix; }

    // writes a Mythic Keystone's dungeon, level and the current week's affixes of that level into its item modifiers
    static void SetKeystone(Item* keystone, Player* owner, int32 mapChallengeModeId, uint32 level);
    // the player's Mythic Keystone for that dungeon and level: the keystone it holds is rewritten, or a new one is stored in its
    // bags (created = true); nullptr with error set when the dungeon or the level is invalid or the bags have no room
    static Item* GiveKeystone(Player* player, int32 mapChallengeModeId, uint32 level, bool& created, std::string& error);

    // the timed score of a keystone level without the time bonus
    float GetBaseScore(uint32 level) const;
    // the score of a run of the level that took durationMs against a timer of timeLimitMs
    float ComputeRunScore(uint32 level, uint32 durationMs, uint32 timeLimitMs) const;
    // the score a character_mythic_plus_run row stands for: its runScore, or the score computed from its level and duration when 0
    float GetStoredRunScore(int32 mapChallengeModeId, uint32 level, int32 durationMs, float runScore) const;

    // the player's best scored run per season pool dungeon, read from its DungeonScore update field
    std::vector<MythicPlusScoredRun> GetPlayerBestRuns(Player const* player) const;
    // the dungeon score of one map (0 without a run) and the rating (the sum over the season pool) of the player
    float GetPlayerMapScore(Player const* player, int32 mapChallengeModeId) const;
    float GetPlayerRating(Player const* player) const;
    // fills the player's DungeonScore update fields (PlayerData summary, ActivePlayerData season data) from its best runs
    void SetPlayerBestRuns(Player* player, std::vector<MythicPlusScoredRun> const& bestRuns, int32 totalRuns) const;
    // the DungeonScore update fields from the character_mythic_plus_run rows of the season (CHAR_SEL_CHARACTER_MYTHIC_PLUS_RUNS_BY_SEASON)
    void LoadPlayerScore(Player* player, PreparedQueryResult result) const;
    // a finished run of the player: the map's best run is replaced when the score is higher; returns the map's previous score
    float AddPlayerRun(Player* player, WorldPackets::MythicPlus::MythicPlusRun const& run, float score) const;

    // the chest at the end of a run in that dungeon, nullptr without one
    MythicPlusEndChest const* GetEndChest(uint32 mapChallengeModeId) const;
    // the wall in front of the party during the countdown in that dungeon, nullptr without one
    MythicPlusStartDoor const* GetStartDoor(uint32 mapChallengeModeId) const;

    // the end-of-run loot of a keystone run: MYTHIC_PLUS_END_OF_RUN_ITEMS items, MYTHIC_PLUS_END_OF_RUN_TIMED_ITEMS more when timed,
    // each for a random member, from the dungeon's Encounter Journal loot for that member's loot specialization, with the item
    // bonuses of ItemContext::MythicPlus_End_of_Run at the keystone level
    std::vector<MythicPlusLootResult> SelectEndOfRunLoot(std::vector<Player*> const& members, MapChallengeModeEntry const* challengeMode, uint32 level, bool inTime) const;
    // puts a selected item into the player's bags, or mails it when they have no room
    bool GiveEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, MythicPlusLootResult& result) const;
    bool MailEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, MythicPlusLootResult& result) const;
    // selects and gives one end-of-run item (no item when the player's loot specialization has none in the dungeon)
    bool AwardEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level, MythicPlusLootResult& result) const;

private:
    MythicPlusMgr() = default;

    void LoadEndChests();
    void LoadStartDoors();
    bool SelectEndOfRunItem(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level, MythicPlusLootResult& result) const;

    std::unordered_map<uint32, MythicPlusEndChest> _endChests;
    std::unordered_map<uint32, MythicPlusStartDoor> _startDoors;
    std::vector<int32> _seasonMaps;
    std::vector<int32> _seasonAffixes;
    std::vector<int32> _rotatingAffixes;
    std::array<int32, 2> _alternatingAffixes = { };
    int32 _finalAffix = 0;
    std::array<uint32, MAX_KEYSTONE_AFFIXES> _affixLevels = { 5, 7, 10, 12 };
    KeystoneAffixes _affixOverride = { };
    bool _hasAffixOverride = false;
    bool _hasLindormisGuidance = false;

    QueryCallbackProcessor _queryCallbacks;
    AsyncCallbackProcessor<TransactionCallback> _transactionCallbacks;
};

#define sMythicPlusMgr MythicPlusMgr::instance()

#endif // TRINITYCORE_MYTHIC_PLUS_MGR_H
