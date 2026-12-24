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

#include "PreyRewards.h"
#include "BotSpecMgr.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Loot.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QueryPackets.h"
#include "QuestDef.h"
#include "Random.h"
#include "ReputationMgr.h"
#include "SpellAuraEffects.h"
#include "Timer.h"
#include "WeeklyRewards.h"
#include "World.h"
#include <algorithm>
#include <numeric>

namespace
{
// The first four containers of a week are created with Quest_Bonus_Loot: only they can hold the weekly item
constexpr uint32 WEEKLY_ITEM_CONTAINERS = 4;

constexpr uint32 ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY = 188;

// Bonus Roll 3.0: its confirmation prompt reads the BonusRoll.db2 row from the first effect's amount
constexpr uint32 SPELL_BONUS_ROLL_PROMPT = 259072;

// The Hunt Table shows one bar per highest unlocked difficulty (account data element 188), each with its own maximum:
// the hunts of a week
struct HuntsAvailableBar
{
    uint32 DataElement;
    uint32 Max;
};

constexpr std::array<HuntsAvailableBar, Prey::REWARD_DIFFICULTY_MAX> HUNTS_AVAILABLE_BARS =
{{
    { 290, 4 },
    { 289, 10 },
    { 142, 15 }
}};

uint32 ComputeItemLevel(ItemTemplate const* proto, std::vector<int32> const& bonusListIDs, uint32 playerLevel)
{
    BonusData bonusData;
    bonusData.Initialize(proto);
    for (int32 bonusListId : bonusListIDs)
        bonusData.AddBonusList(bonusListId);

    return Item::GetItemLevel(proto, bonusData, playerLevel, 0, 0, 0, 0, false, 0, 0);
}

std::vector<int32> GetEquipmentBonusLists(uint32 itemId, int32 trackBonusListId)
{
    std::vector<int32> bonusListIDs = ItemBonusMgr::GetBonusListsForItem(itemId, ItemBonusMgr::ItemBonusGenerationParams(ItemContext::Quest_Reward));
    bonusListIDs.push_back(trackBonusListId);
    return bonusListIDs;
}

void CheckItemLevels(char const* table, uint32 key, std::vector<uint32> const& equipment, int32 bonusListId, uint32 expected)
{
    for (uint32 itemId : equipment)
    {
        uint32 itemLevel = ComputeItemLevel(sObjectMgr->GetItemTemplate(itemId), GetEquipmentBonusLists(itemId, bonusListId), sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
        if (itemLevel != expected)
            TC_LOG_ERROR("sql.sql", "Table `{}` key {}: item {} has item level {} with BonusListID {}, not {}", table, key, itemId, itemLevel, bonusListId, expected);
    }
}
}

uint32 Prey::GetLootSpecialization(Player const* player)
{
    return player->GetLootSpecId() ? player->GetLootSpecId() : AsUnderlyingType(player->GetPrimarySpecialization());
}

// ItemSpec.db2 matches a weapon by its type alone, so an agility staff passes for a mage: the main stat decides beside
// it. An item without a main stat fits every specialization.
bool Prey::HasMainStatOf(ItemTemplate const* proto, uint32 specializationId)
{
    uint32 specStat = BotSpecMgr::MainStatOf(specializationId); // 0 strength, 1 agility, 2 intellect
    uint32 itemStats = 0;
    for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
    {
        switch (proto->GetStatModifierBonusStat(i))
        {
            case ITEM_MOD_STRENGTH:     itemStats |= 0b001; break;
            case ITEM_MOD_AGILITY:      itemStats |= 0b010; break;
            case ITEM_MOD_INTELLECT:    itemStats |= 0b100; break;
            case ITEM_MOD_AGI_STR:      itemStats |= 0b011; break;
            case ITEM_MOD_AGI_INT:      itemStats |= 0b110; break;
            case ITEM_MOD_STR_INT:      itemStats |= 0b101; break;
            case ITEM_MOD_AGI_STR_INT:  itemStats |= 0b111; break;
            default:
                break;
        }
    }

    return !itemStats || specStat > 2 || (itemStats & (1 << specStat));
}


void PlayerPreyRewards::LoadFromDB(PreparedQueryResult weekly, PreparedQueryResult transmuted)
{
    if (weekly)
    {
        do
        {
            Field* fields = weekly->Fetch();
            uint8 difficulty = fields[0].GetUInt8();
            if (difficulty && difficulty <= Prey::REWARD_DIFFICULTY_MAX)
            {
                _hunts[difficulty - 1] = fields[1].GetUInt32();
                _bonusChests[difficulty - 1] = fields[2].GetUInt32();
            }
        } while (weekly->NextRow());
    }

    if (transmuted)
    {
        do
        {
            Field* fields = transmuted->Fetch();
            _transmuted.emplace(fields[0].GetUInt8(), fields[1].GetUInt32());
        } while (transmuted->NextRow());
    }
}

void PlayerPreyRewards::SaveToDB(CharacterDatabaseTransaction trans)
{
    CharacterDatabasePreparedStatement* stmt = nullptr;
    for (auto const& [difficulty, itemId] : _newTransmuted)
    {
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_PREY_TRANSMUTED);
        stmt->setUInt64(0, _owner->GetGUID().GetCounter());
        stmt->setUInt8(1, difficulty);
        stmt->setUInt32(2, itemId);
        trans->Append(stmt);
    }
    _newTransmuted.clear();

    if (!_changed)
        return;

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHARACTER_PREY_WEEKLY);
    stmt->setUInt64(0, _owner->GetGUID().GetCounter());
    trans->Append(stmt);

    for (std::size_t i = 0; i < _hunts.size(); ++i)
    {
        if (!_hunts[i] && !_bonusChests[i])
            continue;

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_PREY_WEEKLY);
        stmt->setUInt64(0, _owner->GetGUID().GetCounter());
        stmt->setUInt8(1, uint8(i + 1));
        stmt->setUInt32(2, _hunts[i]);
        stmt->setUInt32(3, _bonusChests[i]);
        trans->Append(stmt);
    }

    _changed = false;
}

void PlayerPreyRewards::ResetWeekly()
{
    if (uint32 hunts = GetWeeklyHunts())
        TC_LOG_INFO("server.preyrewards", "PreyRewards: {} weekly reset, {} hunts cleared", _owner->GetName(), hunts);

    _hunts.fill(0);
    _bonusChests.fill(0);
    _changed = false;
    UpdateHuntsAvailable();
}

uint32 PlayerPreyRewards::GetWeeklyHunts() const
{
    return std::accumulate(_hunts.begin(), _hunts.end(), 0u);
}

uint32 PlayerPreyRewards::GetWeeklyCap() const
{
    std::variant<int64, float> const element = _owner->GetDataElementAccount(ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY);
    int64 const* unlocked = std::get_if<int64>(&element);
    std::size_t const difficulty = std::clamp<int64>(unlocked ? *unlocked : 1, 1, Prey::REWARD_DIFFICULTY_MAX);
    return HUNTS_AVAILABLE_BARS[difficulty - 1].Max;
}

bool PlayerPreyRewards::AddBonusChest(uint8 difficulty)
{
    if (std::ranges::any_of(_bonusChests, [](uint32 chests) { return chests != 0; }))
        return false;

    ++_bonusChests[difficulty - 1];
    _changed = true;
    return true;
}

void PlayerPreyRewards::AddTransmuted(uint8 difficulty, uint32 itemId)
{
    if (_transmuted.emplace(difficulty, itemId).second)
        _newTransmuted.emplace_back(difficulty, itemId);
}

void PlayerPreyRewards::AddHunt(uint8 difficulty)
{
    ++_hunts[difficulty - 1];
    _changed = true;
    UpdateHuntsAvailable();
}

void PlayerPreyRewards::UpdateHuntsAvailable() const
{
    uint32 const hunts = GetWeeklyHunts();
    for (HuntsAvailableBar const& bar : HUNTS_AVAILABLE_BARS)
        _owner->SetDataElementCharacter(bar.DataElement, int64(bar.Max - std::min(hunts, bar.Max)));
}

PreyRewardMgr* PreyRewardMgr::instance()
{
    static PreyRewardMgr instance;
    return &instance;
}

void PreyRewardMgr::LoadFromDB()
{
    uint32 oldMSTime = getMSTime();
    _hunts.clear();
    _difficulties.clear();
    _containers.clear();
    _equipment.clear();
    _journey.clear();
    _bonusRolls.clear();

    //                                                   0         1           2           3             4            5
    if (QueryResult result = WorldDatabase.Query("SELECT Difficulty, ChestItemID, SackItemID, WeeklyChests, VaultSource, VaultLevel FROM prey_reward_difficulty"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint8 difficulty = fields[0].GetUInt8();
            DifficultyReward reward;
            reward.ChestItem = fields[1].GetUInt32();
            reward.SackItem = fields[2].GetUInt32();
            reward.WeeklyChests = fields[3].GetUInt32();
            reward.VaultSource = fields[4].GetUInt8();
            reward.VaultLevel = fields[5].GetInt32();
            if (!difficulty || difficulty > Prey::REWARD_DIFFICULTY_MAX || !sObjectMgr->GetItemTemplate(reward.ChestItem) || !sObjectMgr->GetItemTemplate(reward.SackItem))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_difficulty` has Difficulty {} out of range or with an unknown chest {} or sack {}, skipped", difficulty, reward.ChestItem, reward.SackItem);
                continue;
            }

            _difficulties[difficulty] = std::move(reward);
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT Difficulty, CurrencyID, Amount FROM prey_reward_currency ORDER BY Difficulty, CurrencyID"))
    {
        do
        {
            Field* fields = result->Fetch();
            auto itr = _difficulties.find(fields[0].GetUInt8());
            CurrencyReward currency{ .CurrencyId = fields[1].GetUInt32(), .Amount = fields[2].GetUInt32() };
            if (itr == _difficulties.end() || !sCurrencyTypesStore.HasRecord(currency.CurrencyId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_currency` has unknown Difficulty {} or CurrencyID {}, skipped", fields[0].GetUInt8(), currency.CurrencyId);
                continue;
            }

            itr->second.Currencies.push_back(currency);
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT FromHunt, CurrencyID, Amount FROM prey_reward_journey ORDER BY FromHunt"))
    {
        do
        {
            Field* fields = result->Fetch();
            JourneyStep step{ .FromHunt = fields[0].GetUInt32(), .Reward = { .CurrencyId = fields[1].GetUInt32(), .Amount = fields[2].GetUInt32() } };
            if (!sCurrencyTypesStore.HasRecord(step.Reward.CurrencyId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_journey` has unknown CurrencyID {}, skipped", step.Reward.CurrencyId);
                continue;
            }

            _journey.push_back(step);
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT QuestID, Difficulty FROM prey_reward_hunt"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 questId = fields[0].GetUInt32();
            uint8 difficulty = fields[1].GetUInt8();
            if (!sObjectMgr->GetQuestTemplate(questId) || !_difficulties.contains(difficulty))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_hunt` has unknown QuestID {} or Difficulty {}, skipped", questId, difficulty);
                continue;
            }

            _hunts[questId] = difficulty;
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT ItemID FROM prey_reward_equipment ORDER BY ItemID"))
    {
        do
        {
            uint32 itemId = (*result)[0].GetUInt32();
            if (!sObjectMgr->GetItemTemplate(itemId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_equipment` has unknown ItemID {}, skipped", itemId);
                continue;
            }

            _equipment.push_back(itemId);
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT Difficulty, BonusRollID, CurrencyID, Cost, BonusListID, ItemLevel FROM prey_reward_bonus_roll"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint8 difficulty = fields[0].GetUInt8();
            BonusRoll roll{ .BonusRollId = fields[1].GetUInt32(), .CurrencyId = fields[2].GetUInt32(), .Cost = fields[3].GetUInt32(), .BonusListId = fields[4].GetInt32(), .ItemLevel = fields[5].GetUInt32() };
            if (!_difficulties.contains(difficulty) || !sCurrencyTypesStore.HasRecord(roll.CurrencyId))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_bonus_roll` has unknown Difficulty {} or CurrencyID {}, skipped", difficulty, roll.CurrencyId);
                continue;
            }

            CheckItemLevels("prey_reward_bonus_roll", difficulty, _equipment, roll.BonusListId, roll.ItemLevel);
            _bonusRolls[difficulty] = roll;
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT ItemID, BonusListID, ItemLevel, WeeklyItemID, WeeklyItemChance FROM prey_reward_container"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 itemId = fields[0].GetUInt32();
            Container container{ .BonusListId = fields[1].GetInt32(), .ItemLevel = fields[2].GetUInt32(), .WeeklyItem = fields[3].GetUInt32(), .WeeklyItemChance = fields[4].GetFloat() };
            if (!sObjectMgr->GetItemTemplate(itemId) || (container.WeeklyItem && !sObjectMgr->GetItemTemplate(container.WeeklyItem)))
            {
                TC_LOG_ERROR("sql.sql", "Table `prey_reward_container` has unknown ItemID {} or WeeklyItemID {}, skipped", itemId, container.WeeklyItem);
                continue;
            }

            if (container.BonusListId)
                CheckItemLevels("prey_reward_container", itemId, _equipment, container.BonusListId, container.ItemLevel);

            _containers[itemId] = container;
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded the rewards of {} Prey hunts ({} difficulties, {} containers, {} pieces of equipment) in {} ms",
        _hunts.size(), _difficulties.size(), _containers.size(), _equipment.size(), GetMSTimeDiffToNow(oldMSTime));
}

uint8 PreyRewardMgr::GetHuntDifficulty(uint32 questId) const
{
    auto itr = _hunts.find(questId);
    return itr != _hunts.end() ? itr->second : 0;
}

bool PreyRewardMgr::CanStartHunt(Player const* player) const
{
    return player->GetPreyRewards()->GetWeeklyHunts() < player->GetPreyRewards()->GetWeeklyCap();
}

int32 PreyRewardMgr::GetJourneyRank(Player const* player) const
{
    return player->GetReputationMgr().GetRenownLevel(sFactionStore.LookupEntry(Prey::FACTION_PREYHUNTERS_JOURNEY));
}

PreyRewardMgr::HuntReward PreyRewardMgr::GetHuntReward(DifficultyReward const& reward, uint32 hunt, uint32 huntOfDifficulty) const
{
    HuntReward huntReward;
    huntReward.ContainerItem = huntOfDifficulty <= reward.WeeklyChests ? reward.ChestItem : reward.SackItem;
    huntReward.ContainerContext = hunt <= WEEKLY_ITEM_CONTAINERS ? ItemContext::Quest_Bonus_Loot : ItemContext::Quest_Reward;
    huntReward.Currencies = reward.Currencies;

    JourneyStep const* journey = nullptr;
    for (JourneyStep const& step : _journey)
        if (step.FromHunt <= hunt)
            journey = &step;

    if (journey)
        huntReward.Currencies.push_back(journey->Reward);

    // a journey point is 100 of its currency
    for (CurrencyReward& currency : huntReward.Currencies)
        currency.Amount *= sCurrencyTypesStore.AssertEntry(currency.CurrencyId)->GetScaler();

    return huntReward;
}

void PreyRewardMgr::FillRewardPreview(Player const* player, Quest const* quest, uint32 treasurePickerId, WorldPackets::Query::TreasurePickerPick& treasure) const
{
    auto itr = _difficulties.find(GetHuntDifficulty(quest->GetQuestId()));
    if (itr == _difficulties.end())
        return;

    // The client asks for each picker of the quest and lists all answers together: the lowest one carries the whole reward
    std::vector<int32> const& pickers = quest->GetTreasurePickerId();
    if (pickers.empty() || uint32(*std::ranges::min_element(pickers)) != treasurePickerId)
        return;

    PlayerPreyRewards const* weekly = player->GetPreyRewards();
    HuntReward const reward = GetHuntReward(itr->second, weekly->GetWeeklyHunts() + 1, weekly->GetWeeklyHunts(itr->first) + 1);

    WorldPackets::Query::TreasurePickItem& container = treasure.ItemPicks.emplace_back();
    container.Item.ItemID = reward.ContainerItem;
    container.Quantity = 1;

    for (CurrencyReward const& currency : reward.Currencies)
    {
        WorldPackets::Query::TreasurePickCurrency& pick = treasure.CurrencyPicks.emplace_back();
        pick.CurrencyID = currency.CurrencyId;
        pick.Quantity = currency.Amount;
    }
}

void PreyRewardMgr::OnQuestRewarded(Player* player, Quest const* quest) const
{
    uint8 difficulty = GetHuntDifficulty(quest->GetQuestId());
    auto itr = _difficulties.find(difficulty);
    if (itr == _difficulties.end())
        return;

    DifficultyReward const& reward = itr->second;
    PlayerPreyRewards* weekly = player->GetPreyRewards();
    weekly->AddHunt(difficulty);
    uint32 hunt = weekly->GetWeeklyHunts();
    uint32 huntOfDifficulty = weekly->GetWeeklyHunts(difficulty);

    HuntReward const huntReward = GetHuntReward(reward, hunt, huntOfDifficulty);
    uint32 containerId = huntReward.ContainerItem;
    ItemContext context = huntReward.ContainerContext;
    ItemPosCountVec dest;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, containerId, 1) == EQUIP_ERR_OK)
    {
        Item* container = player->StoreNewItem(dest, containerId, true, {}, {}, context);
        player->SendNewItem(container, 1, true, false);
    }
    else
        player->SendItemRetrievalMail(containerId, 1, context);

    TC_LOG_INFO("server.preyrewards", "PreyRewards: {} turned in quest {} (difficulty {}): hunt {} of the week, {} of the difficulty, container {}",
        player->GetName(), quest->GetQuestId(), difficulty, hunt, huntOfDifficulty, containerId);

    for (CurrencyReward const& currency : huntReward.Currencies)
    {
        player->AddCurrency(currency.CurrencyId, currency.Amount, CurrencyGainSource::QuestReward);
        TC_LOG_INFO("server.preyrewards", "PreyRewards: {} currency {} +{}, now {}", player->GetName(), currency.CurrencyId,
            currency.Amount / sCurrencyTypesStore.AssertEntry(currency.CurrencyId)->GetScaler(), player->GetCurrencyQuantity(currency.CurrencyId));
    }

    if (!_journey.empty())
    {
        FactionEntry const* faction = sFactionStore.LookupEntry(Prey::FACTION_PREYHUNTERS_JOURNEY);
        TC_LOG_INFO("server.preyrewards", "PreyRewards: {} Preyhunter's Journey rank {}, {} toward the next", player->GetName(), GetJourneyRank(player), player->GetReputationMgr().GetReputation(faction));
    }

    if (reward.VaultSource)
        sWeeklyRewardMgr->CreditWorldActivity(player, WeeklyRewardWorldSource(reward.VaultSource), reward.VaultLevel, player->GetMapId());

    OfferBonusRoll(player, difficulty);
}

std::vector<uint32> PreyRewardMgr::GetEquipmentFor(Player const* player) const
{
    std::vector<uint32> equipment;
    std::ranges::copy_if(_equipment, std::back_inserter(equipment), [&](uint32 itemId)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        return proto->IsUsableByLootSpecialization(player, false) && Prey::HasMainStatOf(proto, Prey::GetLootSpecialization(player));
    });
    return equipment;
}

void PreyRewardMgr::OfferBonusRoll(Player* player, uint8 difficulty) const
{
    auto itr = _bonusRolls.find(difficulty);
    if (itr == _bonusRolls.end() || player->GetCurrencyQuantity(itr->second.CurrencyId) < itr->second.Cost)
        return;

    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
    args.AddSpellBP0(int32(itr->second.BonusRollId));
    player->CastSpell(player, SPELL_BONUS_ROLL_PROMPT, args);
    TC_LOG_INFO("server.preyrewards", "PreyRewards: {} is offered bonus roll {} for {} of currency {}, has {}", player->GetName(), itr->second.BonusRollId,
        itr->second.Cost, itr->second.CurrencyId, player->GetCurrencyQuantity(itr->second.CurrencyId));
}

bool PreyRewardMgr::RollBonus(Player* player) const
{
    AuraEffect const* prompt = player->GetAuraEffect(SPELL_BONUS_ROLL_PROMPT, EFFECT_0);
    if (!prompt)
        return false;

    auto itr = std::ranges::find_if(_bonusRolls, [&](auto const& roll) { return int32(roll.second.BonusRollId) == prompt->GetAmountAsInt(); });
    if (itr == _bonusRolls.end())
        return false;

    auto const& [difficulty, roll] = *itr;
    PlayerPreyRewards* rewards = player->GetPreyRewards();
    std::vector<uint32> const equipment = GetEquipmentFor(player);
    std::vector<uint32> candidates;
    std::ranges::copy_if(equipment, std::back_inserter(candidates), [&](uint32 itemId) { return !rewards->HasTransmuted(difficulty, itemId); });
    if (candidates.empty())
        candidates = equipment;

    if (candidates.empty() || player->GetCurrencyQuantity(roll.CurrencyId) < roll.Cost)
        return false;

    uint32 const itemId = Trinity::Containers::SelectRandomContainerElement(candidates);
    ItemPosCountVec dest;
    if (InventoryResult const result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1); result != EQUIP_ERR_OK)
    {
        player->SendEquipError(result, nullptr, nullptr, itemId);
        return false;
    }

    player->RemoveAurasDueToSpell(SPELL_BONUS_ROLL_PROMPT);
    player->RemoveCurrency(roll.CurrencyId, roll.Cost, CurrencyDestroyReason::BonusRoll);
    rewards->AddTransmuted(difficulty, itemId);

    std::vector<int32> const bonusListIDs = GetEquipmentBonusLists(itemId, roll.BonusListId);
    Item* item = player->StoreNewItem(dest, itemId, true, 0, GuidSet(), ItemContext::Quest_Reward, &bonusListIDs);
    player->SendNewItem(item, 1, false, false, true);
    // the prompt's result: the client drops a toast of method Default
    player->SendDisplayToast(itemId, DisplayToastType::NewItem, true, 1, DisplayToastMethod::Loot, 0, item);

    TC_LOG_INFO("server.preyrewards", "PreyRewards: {} (loot specialization {}) bonus roll {}: item {} at item level {}, one of {} left of {}; currency {} -{}, now {}",
        player->GetName(), Prey::GetLootSpecialization(player), roll.BonusRollId, itemId, item->GetItemLevel(player), candidates.size(), equipment.size(),
        roll.CurrencyId, roll.Cost, player->GetCurrencyQuantity(roll.CurrencyId));
    return true;
}

void PreyRewardMgr::AddContainerLoot(Player const* player, Item const* container, Loot& loot) const
{
    auto itr = _containers.find(container->GetEntry());
    if (itr == _containers.end())
        return;

    if (itr->second.BonusListId)
    {
        std::vector<uint32> const candidates = GetEquipmentFor(player);
        if (!candidates.empty())
        {
            uint32 itemId = Trinity::Containers::SelectRandomContainerElement(candidates);
            loot.AddItem(LootStoreItem(itemId, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
            LootItem& lootItem = loot.items.back();
            lootItem.context = ItemContext::Quest_Reward;
            lootItem.BonusListIDs = GetEquipmentBonusLists(itemId, itr->second.BonusListId);
            TC_LOG_INFO("server.preyrewards", "PreyRewards: {} (loot specialization {}) opened {}: item {} at item level {}, one of {}", player->GetName(),
                Prey::GetLootSpecialization(player), container->GetEntry(), itemId,
                ComputeItemLevel(sObjectMgr->GetItemTemplate(itemId), lootItem.BonusListIDs, player->GetLevel()), candidates.size());
        }
        else
            TC_LOG_ERROR("server.preyrewards", "PreyRewards: {} opened {}: no equipment for the loot specialization", player->GetName(), container->GetEntry());
    }

    if (itr->second.WeeklyItem && container->GetContext() == ItemContext::Quest_Bonus_Loot && roll_chance(itr->second.WeeklyItemChance))
        loot.AddItem(LootStoreItem(itr->second.WeeklyItem, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
}
