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

#include "ScriptMgr.h"
#include "Bag.h"
#include "BotRbac.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Creature.h"
#include "Item.h"
#include "Loot.h"
#include "LootPackets.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "PreyRewards.h"
#include "SpellPackets.h"
#include "StringFormat.h"
#include "WorldSession.h"

using namespace Trinity::ChatCommands;

class prey_commandscript : public CommandScript
{
public:
    prey_commandscript() : CommandScript("prey_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable preyCommandTable =
        {
            { "info", HandlePreyInfoCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "offer", HandlePreyOfferCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "progress", HandlePreyProgressCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "open", HandlePreyOpenCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "buy",  HandlePreyBuyCommand,  rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "prey", preyCommandTable },
        };
        return commandTable;
    }

    static Player* GetTarget(ChatHandler* handler, PlayerIdentifier const& target)
    {
        Player* player = target.GetConnectedPlayer();
        if (!player || !player->IsInWorld())
        {
            handler->SendSysMessage("That player is not in the world.");
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        return player;
    }

    // .prey info <player>: the week's hunts by difficulty, the cap and the Preyhunter's Journey rank
    static constexpr uint32 UNLOCKED_DIFFICULTY = 188; // PlayerDataElementAccount

    static bool HandlePreyInfoCommand(ChatHandler* handler, PlayerIdentifier target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        PlayerPreyRewards const* weekly = player->GetPreyRewards();
        handler->SendSysMessage(Trinity::StringFormat("Prey of {}: {} of {} hunts this week (Normal {}, Hard {}, Nightmare {}), another hunt {}, Preyhunter's Journey rank {}, difficulty {} unlocked",
            player->GetName(), weekly->GetWeeklyHunts(), Prey::WEEKLY_HUNT_CAP, weekly->GetWeeklyHunts(1), weekly->GetWeeklyHunts(2), weekly->GetWeeklyHunts(3),
            sPreyRewardMgr->CanStartHunt(player) ? "allowed" : "refused", sPreyRewardMgr->GetJourneyRank(player), std::get<int64>(player->GetDataElementAccount(UNLOCKED_DIFFICULTY))));
        return true;
    }

    // .prey offer <quest> <zone>: the Hunt Table offers this hunt until the offers are recomputed, once a minute
    static bool HandlePreyOfferCommand(ChatHandler* handler, uint32 questId, uint8 zone)
    {
        bool const offered = sPreyHuntMgr->OfferHunt(questId, zone);
        handler->SendSysMessage(Trinity::StringFormat("Hunt {} in zone {} is {}.", questId, zone, offered ? "offered" : "unknown"));
        if (!offered)
            handler->SetSentErrorMessage(true);
        return offered;
    }

    // .prey progress <player> <amount>: sets the progress of the player's hunt
    static bool HandlePreyProgressCommand(ChatHandler* handler, PlayerIdentifier target, uint32 amount)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        bool const set = sPreyHuntMgr->SetHuntProgress(player, amount);
        handler->SendSysMessage(Trinity::StringFormat("{} {}.", player->GetName(), set ? "has the progress" : "has no hunt whose target hides"));
        if (!set)
            handler->SetSentErrorMessage(true);
        return set;
    }

    // .prey open <player> <item>: opens a carried chest or sack and takes everything in it, through the client's own handlers
    static bool HandlePreyOpenCommand(ChatHandler* handler, PlayerIdentifier target, uint32 itemId)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        Item* container = player->GetItemByEntry(itemId);
        if (!container)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} carries no item {}.", player->GetName(), itemId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        WorldSession* session = player->GetSession();
        WorldPackets::Spells::OpenItem open((WorldPacket(CMSG_OPEN_ITEM)));
        open.Slot = container->GetBagSlot();
        open.PackSlot = container->GetSlot();
        session->HandleOpenItemOpcode(open);

        Loot* loot = container->m_loot.get();
        if (!loot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Item {} gave no loot.", itemId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint64 money = player->GetMoney();
        WorldPackets::Loot::LootMoney lootMoney((WorldPacket(CMSG_LOOT_MONEY)));
        session->HandleLootMoneyOpcode(lootMoney);
        std::string contents = Trinity::StringFormat("{} copper", player->GetMoney() - money);
        for (std::size_t slot = 0; slot < loot->items.size(); ++slot)
        {
            uint32 lootId = loot->items[slot].itemid;
            contents += Trinity::StringFormat(", {} {} x{}", loot->items[slot].type == LootItemType::Currency ? "currency" : "item", lootId, uint32(loot->items[slot].count));
            player->StoreLootItem(loot->GetGUID(), uint8(slot), loot);
            if (loot->items[slot].type == LootItemType::Item)
                if (Item const* looted = player->GetItemByEntry(lootId))
                    contents += Trinity::StringFormat(" (item level {})", looted->GetItemLevel(player));
        }
        session->DoLootRelease(loot);
        handler->SendSysMessage(Trinity::StringFormat("{} opened {}: {}", player->GetName(), itemId, contents));
        return true;
    }

    // .prey buy <player> <vendor creature> <item>: buys one item from the vendor nearby, with every check of the client's purchase
    static bool HandlePreyBuyCommand(ChatHandler* handler, PlayerIdentifier target, uint32 vendorEntry, uint32 itemId)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        Creature* vendor = player->FindNearestCreature(vendorEntry, INTERACTION_DISTANCE);
        VendorItemData const* stock = vendor ? vendor->GetVendorItems() : nullptr;
        if (!stock)
        {
            handler->SendSysMessage(Trinity::StringFormat("No vendor {} within reach of {}.", vendorEntry, player->GetName()));
            handler->SetSentErrorMessage(true);
            return false;
        }

        for (uint32 slot = 0; slot < stock->GetItemCount(); ++slot)
        {
            if (stock->GetItem(slot)->item != itemId)
                continue;

            uint32 before = player->GetItemCount(itemId);
            player->BuyItemFromVendorSlot(vendor->GetGUID(), slot, itemId, 1, NULL_BAG, NULL_SLOT);
            bool bought = player->GetItemCount(itemId) > before;
            handler->SendSysMessage(Trinity::StringFormat("{} item {} at {}: {}, Preyhunter's Journey rank {}", player->GetName(), itemId, vendorEntry,
                bought ? "bought" : "refused", sPreyRewardMgr->GetJourneyRank(player)));
            return true;
        }

        handler->SendSysMessage(Trinity::StringFormat("Vendor {} does not sell item {}.", vendorEntry, itemId));
        handler->SetSentErrorMessage(true);
        return false;
    }
};

void AddSC_prey_commandscript()
{
    new prey_commandscript();
}
