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
#include "Timer.h"
#include "WeeklyRewards.h"
#include "World.h"
#include <algorithm>
#include <numeric>

namespace
{
// The first four containers of a week are created with Quest_Bonus_Loot: only they can hold the weekly item
constexpr uint32 WEEKLY_ITEM_CONTAINERS = 4;

// The Hunt Table shows one bar per unlocked difficulty (account data element 188), each with its own maximum
struct HuntsAvailableBar
{
    uint32 DataElement;
    uint32 Max;
};

constexpr std::array<HuntsAvailableBar, 3> HUNTS_AVAILABLE_BARS =
{{
    { 290, 4 },
    { 289, 10 },
    { 142, Prey::WEEKLY_HUNT_CAP }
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

uint32 GetLootSpecialization(Player const* player)
{
    return player->GetLootSpecId() ? player->GetLootSpecId() : AsUnderlyingType(player->GetPrimarySpecialization());
}

// ItemSpec.db2 matches a weapon by its type alone, so an agility staff passes for a mage: the main stat decides beside
// it. An item without a main stat fits every specialization.
bool HasMainStatOf(ItemTemplate const* proto, uint32 specializationId)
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
}

void PlayerPreyRewards::LoadFromDB(PreparedQueryResult result)
{
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint8 difficulty = fields[0].GetUInt8();
        if (difficulty && difficulty <= Prey::REWARD_DIFFICULTY_MAX)
            _hunts[difficulty - 1] = fields[1].GetUInt32();
    } while (result->NextRow());
}

void PlayerPreyRewards::SaveToDB(CharacterDatabaseTransaction trans)
{
    if (!_changed)
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHARACTER_PREY_WEEKLY);
    stmt->setUInt64(0, _owner->GetGUID().GetCounter());
    trans->Append(stmt);

    for (std::size_t i = 0; i < _hunts.size(); ++i)
    {
        if (!_hunts[i])
            continue;

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_PREY_WEEKLY);
        stmt->setUInt64(0, _owner->GetGUID().GetCounter());
        stmt->setUInt8(1, uint8(i + 1));
        stmt->setUInt32(2, _hunts[i]);
        trans->Append(stmt);
    }

    _changed = false;
}

void PlayerPreyRewards::ResetWeekly()
{
    if (uint32 hunts = GetWeeklyHunts())
        TC_LOG_INFO("server.preyrewards", "PreyRewards: {} weekly reset, {} hunts cleared", _owner->GetName(), hunts);

    _hunts.fill(0);
    _changed = false;
    UpdateHuntsAvailable();
}

uint32 PlayerPreyRewards::GetWeeklyHunts() const
{
    return std::accumulate(_hunts.begin(), _hunts.end(), 0u);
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
            {
                for (uint32 equipment : _equipment)
                {
                    uint32 itemLevel = ComputeItemLevel(sObjectMgr->GetItemTemplate(equipment), GetEquipmentBonusLists(equipment, container.BonusListId), sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
                    if (itemLevel != container.ItemLevel)
                        TC_LOG_ERROR("sql.sql", "Table `prey_reward_container` ItemID {}: item {} has item level {} with BonusListID {}, not {}", itemId, equipment, itemLevel, container.BonusListId, container.ItemLevel);
                }
            }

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
    return player->GetPreyRewards()->GetWeeklyHunts() < Prey::WEEKLY_HUNT_CAP;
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
}

void PreyRewardMgr::AddContainerLoot(Player const* player, Item const* container, Loot& loot) const
{
    auto itr = _containers.find(container->GetEntry());
    if (itr == _containers.end())
        return;

    if (itr->second.BonusListId)
    {
        std::vector<uint32> candidates;
        std::ranges::copy_if(_equipment, std::back_inserter(candidates), [&](uint32 itemId)
        {
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
            return proto->IsUsableByLootSpecialization(player, false) && HasMainStatOf(proto, GetLootSpecialization(player));
        });

        if (!candidates.empty())
        {
            uint32 itemId = Trinity::Containers::SelectRandomContainerElement(candidates);
            loot.AddItem(LootStoreItem(itemId, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
            LootItem& lootItem = loot.items.back();
            lootItem.context = ItemContext::Quest_Reward;
            lootItem.BonusListIDs = GetEquipmentBonusLists(itemId, itr->second.BonusListId);
            TC_LOG_INFO("server.preyrewards", "PreyRewards: {} (loot specialization {}) opened {}: item {} at item level {}, one of {}", player->GetName(),
                GetLootSpecialization(player), container->GetEntry(), itemId,
                ComputeItemLevel(sObjectMgr->GetItemTemplate(itemId), lootItem.BonusListIDs, player->GetLevel()), candidates.size());
        }
        else
            TC_LOG_ERROR("server.preyrewards", "PreyRewards: {} opened {}: no equipment for the loot specialization", player->GetName(), container->GetEntry());
    }

    if (itr->second.WeeklyItem && container->GetContext() == ItemContext::Quest_Bonus_Loot && roll_chance(itr->second.WeeklyItemChance))
        loot.AddItem(LootStoreItem(itr->second.WeeklyItem, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
}
