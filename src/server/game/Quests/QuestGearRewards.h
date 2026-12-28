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

#ifndef TRINITYCORE_QUEST_GEAR_REWARDS_H
#define TRINITYCORE_QUEST_GEAR_REWARDS_H

#include "Define.h"
#include "ItemTemplate.h"
#include <array>
#include <unordered_map>
#include <vector>

class Player;
class Quest;

namespace WorldPackets::Query
{
struct TreasurePickerPick;
}

// The items of quests whose reward is a treasure picker. The client data names the picker of a quest but not what it holds.
// `quest_treasure_picker_item` lists the items of the quests they are known for: the character gets every listed item that
// is not equipment and one piece it can use. For the other quests the piece is an estimate: an uncommon item that scales with the character's level, for its loot specialization
// and the slot with the lowest item level. A picker that only a few quests name holds their own item: each of them gives a
// piece. Of the quests that share a picker with many others, some do.
class TC_GAME_API QuestGearRewardMgr
{
public:
    static QuestGearRewardMgr* instance();

    void Load();

    void OnQuestRewarded(Player* player, Quest const* quest) const;
    // The piece this player's turn-in gives now, for the quest window
    void FillRewardPreview(Player const* player, Quest const* quest, uint32 treasurePickerId, WorldPackets::Query::TreasurePickerPick& treasure) const;

private:
    QuestGearRewardMgr() = default;

    struct Piece
    {
        ItemTemplate const* Proto = nullptr;
        std::vector<int32> BonusListIDs;
        uint32 Quantity = 1;
        int32 RequiredLevel = 0;
    };

    struct ListedItems
    {
        std::vector<Piece> Equipment;
        std::vector<Piece> Others;
    };

    static Piece MakePiece(ItemTemplate const* proto, uint32 quantity);
    void LoadListedItems();
    bool GivesGear(Quest const* quest) const;
    static bool CanUse(Player const* player, Piece const& piece);
    static uint32 GetItemLevelFor(Player const* player, Piece const& piece);
    static void Give(Player* player, Quest const* quest, Piece const& piece);
    Piece const* PickListed(Player const* player, std::vector<Piece> const& pieces, std::vector<std::pair<uint32, uint8>> const& slots) const;
    Piece const* PickFor(Player const* player, Quest const* quest) const;
    Piece const* PickForSlot(Player const* player, Quest const* quest, uint8 slot, uint32 wornItemLevel, bool sameExpansion) const;

    std::array<std::vector<Piece>, MAX_INVTYPE> _pieces;    // by inventory type
    std::unordered_map<uint32, ListedItems> _listed;        // by quest
    std::unordered_map<int32, uint32> _questsByPicker;      // treasure picker, number of quests that name it
};

#define sQuestGearRewardMgr QuestGearRewardMgr::instance()

#endif // TRINITYCORE_QUEST_GEAR_REWARDS_H
