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

#include "ScriptHelpers.h"
#include "DelvePackets.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "Player.h"
#include "WorldSession.h"

namespace ScriptHelpers
{
    void SendGossipMessage(Player* player, ObjectGuid gossipGUID, uint32 gossipID, uint32 lfgDungeonsID, 
                           uint32 broadcastTextID, std::vector<GossipOptionData> const& options,
                           std::vector<std::vector<TreasureItemData>> const& treasureItems)
    {
        if (!player || !player->GetSession())
            return;

        WorldPackets::NPC::GossipMessage gossipMessage;
        gossipMessage.GossipGUID = gossipGUID;
        gossipMessage.GossipID = gossipID;
        gossipMessage.LfgDungeonsID = lfgDungeonsID;
        gossipMessage.BroadcastTextID = broadcastTextID;

        for (size_t i = 0; i < options.size() && i < treasureItems.size(); ++i)
        {
            auto& opt = gossipMessage.GossipOptions.emplace_back();
            opt.GossipOptionID = options[i].GossipOptionID;
            opt.OrderIndex = options[i].OrderIndex;
            opt.OptionNPC = GossipOptionNpc::None;
            opt.Text = options[i].Text;
            opt.SpellID = options[i].SpellID;
            opt.Status = static_cast<GossipOptionStatus>(options[i].Status);

            for (auto const& itemData : treasureItems[i])
            {
                WorldPackets::NPC::TreasureItem ti;
                ti.Type = GossipOptionRewardType::Item;
                ti.ID = itemData.ItemID;
                ti.Quantity = itemData.Quantity;
                ti.ItemContext = itemData.ItemContext;
                opt.Treasure.Items.push_back(ti);
            }
        }

        player->GetSession()->SendPacket(gossipMessage.Write());
    }

    void SendShowDelvesCompanionConfigurationUI(Player* player, uint32 companionConfigValue)
    {
        if (!player || !player->GetSession())
            return;

        WorldPackets::Delve::ShowDelvesCompanionConfigurationUI configUI;
        configUI.CompanionConfigValue = companionConfigValue;
        player->GetSession()->SendPacket(configUI.Write());
    }
}
