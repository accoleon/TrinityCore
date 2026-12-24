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

#ifndef TRINITYCORE_PREY_REWARDS_H
#define TRINITYCORE_PREY_REWARDS_H

#include "DatabaseEnvFwd.h"
#include "Define.h"
#include <array>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

class Item;
class Player;
class Quest;
struct ItemTemplate;
struct Loot;

namespace WorldPackets::Query
{
struct TreasurePickerPick;
}

enum class ItemContext : uint8;

namespace Prey
{
// prey_reward_difficulty.Difficulty
constexpr uint8 REWARD_DIFFICULTY_MAX = 3;
constexpr uint32 FACTION_PREYHUNTERS_JOURNEY = 2808;

TC_GAME_API uint32 GetLootSpecialization(Player const* player);
// False for an item with main stats, none of them the specialization's
TC_GAME_API bool HasMainStatOf(ItemTemplate const* proto, uint32 specializationId);
}

// The hunts a character turned in since the weekly reset, by difficulty (character_prey_weekly)
class TC_GAME_API PlayerPreyRewards
{
public:
    explicit PlayerPreyRewards(Player* owner) : _owner(owner) { }

    void LoadFromDB(PreparedQueryResult weekly, PreparedQueryResult transmuted);
    void SaveToDB(CharacterDatabaseTransaction trans);
    // World::ResetWeeklyQuests; the rows of every character are deleted there
    void ResetWeekly();

    uint32 GetWeeklyHunts(uint8 difficulty) const { return difficulty && difficulty <= Prey::REWARD_DIFFICULTY_MAX ? _hunts[difficulty - 1] : 0; }
    uint32 GetWeeklyHunts() const;
    // Hunts the Hunt Table gives in a week: more with each unlocked difficulty
    uint32 GetWeeklyCap() const;
    void AddHunt(uint8 difficulty);
    // The chest of an Afflicted or Tormented Soul; false when this week's was given
    bool AddBonusChest(uint8 difficulty);
    // The items of the Nebulous Voidcore transmutations: none comes twice at a difficulty before all have come
    bool HasTransmuted(uint8 difficulty, uint32 itemId) const { return _transmuted.contains({ difficulty, itemId }); }
    void AddTransmuted(uint8 difficulty, uint32 itemId);
    // The "Hunts Available" bar over the Hunt Table: the client reads the hunts left this week from character data elements
    void UpdateHuntsAvailable() const;

private:
    Player* _owner;
    std::array<uint32, Prey::REWARD_DIFFICULTY_MAX> _hunts = { };
    std::array<uint32, Prey::REWARD_DIFFICULTY_MAX> _bonusChests = { };
    std::set<std::pair<uint8, uint32>> _transmuted;         // difficulty, item
    std::vector<std::pair<uint8, uint32>> _newTransmuted;
    bool _changed = false;
};

// What a Prey hunt gives when its quest is turned in, and what its chests and sacks hold
class TC_GAME_API PreyRewardMgr
{
public:
    static PreyRewardMgr* instance();

    void LoadFromDB();

    // 1 Normal, 2 Hard, 3 Nightmare; 0 when the quest is no hunt
    uint8 GetHuntDifficulty(uint32 questId) const;
    // The weekly cap, for the Hunt Table: false once the character has turned in its hunts of the week
    bool CanStartHunt(Player const* player) const;
    // The Preyhunter's Journey rank, 0 to 10
    int32 GetJourneyRank(Player const* player) const;

    void OnQuestRewarded(Player* player, Quest const* quest) const;
    // The player clicked the roll button of the prompt a turn-in opened: a Nebulous Voidcore becomes a piece of equipment
    bool RollBonus(Player* player) const;
    // What this player's next turn-in of the hunt gives, for the quest window; nothing for any other quest
    void FillRewardPreview(Player const* player, Quest const* quest, uint32 treasurePickerId, WorldPackets::Query::TreasurePickerPick& treasure) const;
    // Adds the piece of equipment and the weekly item of an opened chest or sack; its gold, currency and materials are
    // item_template_addon and item_loot_template rows
    void AddContainerLoot(Player const* player, Item const* container, Loot& loot) const;

private:
    PreyRewardMgr() = default;

    struct CurrencyReward
    {
        uint32 CurrencyId = 0;
        uint32 Amount = 0;
    };

    struct DifficultyReward
    {
        uint32 ChestItem = 0;
        uint32 SackItem = 0;
        uint32 WeeklyChests = 0;
        uint8 VaultSource = 0;
        int32 VaultLevel = 0;
        std::vector<CurrencyReward> Currencies;
    };

    struct HuntReward
    {
        uint32 ContainerItem = 0;
        ItemContext ContainerContext = {};
        std::vector<CurrencyReward> Currencies;             // Amount in the currency's own units
    };

    struct Container
    {
        int32 BonusListId = 0;
        uint32 ItemLevel = 0;
        uint32 WeeklyItem = 0;
        float WeeklyItemChance = 0.0f;
    };

    struct JourneyStep
    {
        uint32 FromHunt = 0;
        CurrencyReward Reward;
    };

    struct BonusRoll
    {
        uint32 BonusRollId = 0;                             // BonusRoll.db2
        uint32 CurrencyId = 0;
        uint32 Cost = 0;
        int32 BonusListId = 0;
        uint32 ItemLevel = 0;
    };

    std::vector<uint32> GetEquipmentFor(Player const* player) const;
    void OfferBonusRoll(Player* player, uint8 difficulty) const;

    HuntReward GetHuntReward(DifficultyReward const& reward, uint32 hunt, uint32 huntOfDifficulty) const;

    std::unordered_map<uint32, uint8> _hunts;               // quest -> difficulty
    std::unordered_map<uint8, DifficultyReward> _difficulties;
    std::unordered_map<uint32, Container> _containers;      // chest or sack item
    std::unordered_map<uint8, BonusRoll> _bonusRolls;       // difficulty
    std::vector<uint32> _equipment;
    std::vector<JourneyStep> _journey;                      // by FromHunt
};

#define sPreyRewardMgr PreyRewardMgr::instance()

#endif // TRINITYCORE_PREY_REWARDS_H
