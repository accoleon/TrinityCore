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

#include "QuestGearRewards.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PreyRewards.h"
#include "QueryPackets.h"
#include "QuestDef.h"
#include "Timer.h"
#include <algorithm>

namespace
{
// A picker named by at most this many quests holds their own reward
constexpr uint32 MAX_QUESTS_OF_OWN_PICKER = 3;
// Of the quests with a shared picker, one in this many gives a piece
constexpr uint32 QUESTS_PER_PIECE = 5;
// Specializations, and with them the item lists of a class, start here
constexpr uint8 MIN_LEVEL = 10;

BonusData GetBonusData(ItemTemplate const* proto, std::vector<int32> const& bonusListIDs)
{
    BonusData bonusData;
    bonusData.Initialize(proto);
    for (int32 bonusListId : bonusListIDs)
        bonusData.AddBonusList(bonusListId);
    return bonusData;
}

// The inventory types a slot is filled with. A hand takes what the character already wields there.
std::vector<uint32> GetInventoryTypesFor(Player const* player, uint8 slot)
{
    switch (slot)
    {
        case EQUIPMENT_SLOT_HEAD:       return { INVTYPE_HEAD };
        case EQUIPMENT_SLOT_NECK:       return { INVTYPE_NECK };
        case EQUIPMENT_SLOT_SHOULDERS:  return { INVTYPE_SHOULDERS };
        case EQUIPMENT_SLOT_CHEST:      return { INVTYPE_CHEST, INVTYPE_ROBE };
        case EQUIPMENT_SLOT_WAIST:      return { INVTYPE_WAIST };
        case EQUIPMENT_SLOT_LEGS:       return { INVTYPE_LEGS };
        case EQUIPMENT_SLOT_FEET:       return { INVTYPE_FEET };
        case EQUIPMENT_SLOT_WRISTS:     return { INVTYPE_WRISTS };
        case EQUIPMENT_SLOT_HANDS:      return { INVTYPE_HANDS };
        case EQUIPMENT_SLOT_FINGER1:
        case EQUIPMENT_SLOT_FINGER2:    return { INVTYPE_FINGER };
        case EQUIPMENT_SLOT_TRINKET1:
        case EQUIPMENT_SLOT_TRINKET2:   return { INVTYPE_TRINKET };
        case EQUIPMENT_SLOT_BACK:       return { INVTYPE_CLOAK };
        case EQUIPMENT_SLOT_MAINHAND:
        case EQUIPMENT_SLOT_OFFHAND:
            if (Item const* worn = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                return { uint32(worn->GetTemplate()->GetInventoryType()) };
            return { };
        default:
            return { };
    }
}
}

QuestGearRewardMgr* QuestGearRewardMgr::instance()
{
    static QuestGearRewardMgr instance;
    return &instance;
}

void QuestGearRewardMgr::Load()
{
    uint32 oldMSTime = getMSTime();
    uint32 count = 0;
    for (std::vector<Piece>& pieces : _pieces)
        pieces.clear();

    _questsByPicker.clear();
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
        for (int32 treasurePickerId : quest->GetTreasurePickerId())
            ++_questsByPicker[treasurePickerId];

    for (auto const& [itemId, itemTemplate] : sObjectMgr->GetItemTemplateStore())
    {
        ItemTemplate const* proto = &itemTemplate;
        if (proto->GetQuality() != ITEM_QUALITY_UNCOMMON || (proto->GetClass() != ITEM_CLASS_ARMOR && proto->GetClass() != ITEM_CLASS_WEAPON)
            || proto->GetInventoryType() == INVTYPE_NON_EQUIP || proto->GetInventoryType() >= MAX_INVTYPE
            || proto->GetRequiredSkill() || proto->GetRequiredSpell() || proto->GetRequiredReputationFaction()
            || proto->GetBaseRequiredLevel() <= 0)
            continue;

        // Only leveling equipment scales with the character
        std::vector<int32> bonusListIDs = ItemBonusMgr::GetBonusListsForItem(itemId, ItemBonusMgr::ItemBonusGenerationParams(ItemContext::Quest_Reward));
        BonusData const bonusData = GetBonusData(proto, bonusListIDs);
        if (!bonusData.PlayerLevelToItemLevelCurveId && !(bonusData.ItemLevelOffsetCurveId && bonusData.ScalingConfigUsesPlayerLevel))
            continue;

        _pieces[proto->GetInventoryType()].push_back({ .Proto = proto, .BonusListIDs = std::move(bonusListIDs) });
        ++count;
    }

    // The same choice after every start
    for (std::vector<Piece>& pieces : _pieces)
        std::ranges::sort(pieces, {}, [](Piece const& piece) { return piece.Proto->GetId(); });

    TC_LOG_INFO("server.loading", ">> Loaded {} pieces of leveling equipment for quest rewards in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
}

bool QuestGearRewardMgr::GivesGear(Quest const* quest) const
{
    return !quest->GetTreasurePickerId().empty()
        && !quest->GetRewItemsCount() && !quest->GetRewChoiceItemsCount() && !quest->GetQuestPackageID()
        && !quest->IsRepeatable() && !quest->IsDaily() && !quest->IsWeekly() && !quest->IsMonthly() && !quest->IsSeasonal()
        && !quest->IsWorldQuest() && !quest->IsDFQuest() && !sPreyRewardMgr->GetHuntDifficulty(quest->GetQuestId())
        && (quest->GetQuestId() % QUESTS_PER_PIECE == 0 || std::ranges::any_of(quest->GetTreasurePickerId(), [this](int32 treasurePickerId)
        {
            auto itr = _questsByPicker.find(treasurePickerId);
            return itr != _questsByPicker.end() && itr->second <= MAX_QUESTS_OF_OWN_PICKER;
        }));
}

QuestGearRewardMgr::Piece const* QuestGearRewardMgr::PickForSlot(Player const* player, Quest const* quest, uint8 slot, uint32 wornItemLevel, bool sameExpansion) const
{
    uint32 const specialization = Prey::GetLootSpecialization(player);
    std::vector<Piece const*> best;
    uint32 bestItemLevel = wornItemLevel;
    for (uint32 inventoryType : GetInventoryTypesFor(player, slot))
    {
        for (Piece const& piece : _pieces[inventoryType])
        {
            ItemTemplate const* proto = piece.Proto;
            if (sameExpansion && int32(proto->GetRequiredExpansion()) != quest->GetExpansion())
                continue;
            if (proto->GetBaseRequiredLevel() > int32(player->GetLevel()) || !(uint32(proto->GetAllowableClass()) & player->GetClassMask())
                || !proto->IsUsableByLootSpecialization(player, false) || !Prey::HasMainStatOf(proto, specialization))
                continue;

            uint32 const itemLevel = Item::GetItemLevel(proto, GetBonusData(proto, piece.BonusListIDs), player->GetLevel(), 0, 0, 0, 0, false, 0, 0);
            if (itemLevel <= wornItemLevel || itemLevel < bestItemLevel)
                continue;
            if (player->CanUseItem(proto) != EQUIP_ERR_OK || player->GetItemCount(proto->GetId(), true))
                continue;

            if (itemLevel > bestItemLevel)
                best.clear();
            bestItemLevel = itemLevel;
            best.push_back(&piece);
        }
    }

    return best.empty() ? nullptr : best[quest->GetQuestId() / QUESTS_PER_PIECE % best.size()];
}

QuestGearRewardMgr::Piece const* QuestGearRewardMgr::PickFor(Player const* player, Quest const* quest) const
{
    if (player->GetLevel() < MIN_LEVEL || !GivesGear(quest))
        return nullptr;

    std::vector<std::pair<uint32, uint8>> slots;            // item level worn, slot
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        Item const* worn = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        slots.emplace_back(worn ? worn->GetItemLevel(player) : 0, slot);
    }

    // A carried piece that beats the weakest slot it fits counts as worn there: turn-ins in a row fill different slots
    player->ForEachItem(ItemSearchLocation::Inventory, [&](Item* carried)
    {
        ItemTemplate const* proto = carried->GetTemplate();
        if (proto->GetInventoryType() == INVTYPE_NON_EQUIP || carried->IsEquipped() || player->CanUseItem(proto) != EQUIP_ERR_OK
            || !proto->IsUsableByLootSpecialization(player, false))
            return ItemSearchCallbackResult::Continue;

        std::pair<uint32, uint8>* weakest = nullptr;
        for (std::pair<uint32, uint8>& candidate : slots)
            if (std::ranges::contains(GetInventoryTypesFor(player, candidate.second), uint32(proto->GetInventoryType())) && (!weakest || candidate < *weakest))
                weakest = &candidate;
        if (weakest)
            weakest->first = std::max(weakest->first, carried->GetItemLevel(player));
        return ItemSearchCallbackResult::Continue;
    });
    std::ranges::sort(slots);

    for (bool sameExpansion : { true, false })
        for (auto const& [itemLevel, slot] : slots)
            if (Piece const* piece = PickForSlot(player, quest, slot, itemLevel, sameExpansion))
                return piece;

    return nullptr;
}

void QuestGearRewardMgr::OnQuestRewarded(Player* player, Quest const* quest) const
{
    Piece const* piece = PickFor(player, quest);
    if (!piece)
        return;

    uint32 const itemId = piece->Proto->GetId();
    ItemPosCountVec dest;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) == EQUIP_ERR_OK)
    {
        if (Item* item = player->StoreNewItem(dest, itemId, true, GenerateItemRandomBonusListId(itemId), {}, ItemContext::Quest_Reward, &piece->BonusListIDs))
        {
            player->SendNewItem(item, 1, true, false);
            TC_LOG_INFO("server.questgear", "QuestGear: {} (level {}) turned in quest {}: item {} '{}', item level {}", player->GetName(), player->GetLevel(),
                quest->GetQuestId(), itemId, piece->Proto->GetName(DEFAULT_LOCALE), item->GetItemLevel(player));
        }
    }
    else
        player->SendItemRetrievalMail(itemId, 1, ItemContext::Quest_Reward);
}

void QuestGearRewardMgr::FillRewardPreview(Player const* player, Quest const* quest, uint32 treasurePickerId, WorldPackets::Query::TreasurePickerPick& treasure) const
{
    // The client asks for each picker of the quest and lists all answers together
    std::vector<int32> const& pickers = quest->GetTreasurePickerId();
    if (pickers.empty() || uint32(*std::ranges::min_element(pickers)) != treasurePickerId)
        return;

    Piece const* piece = PickFor(player, quest);
    if (!piece)
        return;

    WorldPackets::Query::TreasurePickItem& pick = treasure.ItemPicks.emplace_back();
    pick.Item.ItemID = piece->Proto->GetId();
    pick.Quantity = 1;
    if (!piece->BonusListIDs.empty())
    {
        pick.Item.ItemBonus.emplace();
        pick.Item.ItemBonus->Context = ItemContext::Quest_Reward;
        pick.Item.ItemBonus->BonusListIDs = piece->BonusListIDs;
    }
}
