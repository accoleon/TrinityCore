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
#include "BotRbac.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemDefines.h"
#include "MythicPlusMgr.h"
#include "Player.h"
#include "StringFormat.h"
#include <fmt/ranges.h>

using namespace Trinity::ChatCommands;

namespace
{
std::string DescribeAffixes(KeystoneAffixes const& affixes)
{
    std::vector<std::string> names;
    for (int32 affixId : affixes)
    {
        if (!affixId)
            continue;
        KeystoneAffixEntry const* affix = sKeystoneAffixStore.LookupEntry(affixId);
        names.push_back(Trinity::StringFormat("{} {}", affixId, affix ? affix->Name[DEFAULT_LOCALE] : "?"));
    }
    return names.empty() ? std::string("none") : fmt::format("{}", fmt::join(names, ", "));
}
}

class mythicplus_commandscript : public CommandScript
{
public:
    mythicplus_commandscript() : CommandScript("mythicplus_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable mythicPlusCommandTable =
        {
            { "key",  HandleMythicPlusKeyCommand,  rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "info", HandleMythicPlusInfoCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "mythicplus", mythicPlusCommandTable },
        };
        return commandTable;
    }

    // .mythicplus key <mapChallengeModeId> <level> [player]: gives the player (or the selected player, or self) a Mythic Keystone for that
    // dungeon and level with the current week's affixes of that level; a keystone the player already holds is rewritten.
    static bool HandleMythicPlusKeyCommand(ChatHandler* handler, uint32 mapChallengeModeId, uint32 level, Optional<PlayerIdentifier> target)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);

        Player* player = target ? target->GetConnectedPlayer() : nullptr;
        if (!player)
        {
            handler->SendSysMessage("No online player given or selected.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
        if (!challengeMode)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a MapChallengeMode.db2 id.", mapChallengeModeId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (level < 2 || level > 99)
        {
            handler->SendSysMessage(Trinity::StringFormat("Keystone level {} is out of range (2-99).", level));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Item* keystone = player->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
        bool created = false;
        if (!keystone)
        {
            ItemPosCountVec dest;
            InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, MYTHIC_KEYSTONE_ITEM_ID, 1);
            if (msg != EQUIP_ERR_OK)
            {
                player->SendEquipError(msg, nullptr, nullptr, MYTHIC_KEYSTONE_ITEM_ID);
                handler->SendSysMessage(Trinity::StringFormat("Cannot store item {} (InventoryResult {}).", MYTHIC_KEYSTONE_ITEM_ID, uint32(msg)));
                handler->SetSentErrorMessage(true);
                return false;
            }

            keystone = player->StoreNewItem(dest, MYTHIC_KEYSTONE_ITEM_ID, true);
            if (!keystone)
            {
                handler->SendSysMessage(Trinity::StringFormat("Cannot create item {}.", MYTHIC_KEYSTONE_ITEM_ID));
                handler->SetSentErrorMessage(true);
                return false;
            }
            created = true;
        }

        KeystoneAffixes affixes = sMythicPlusMgr->GetKeystoneAffixes(level);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID, mapChallengeModeId);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL, level);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1, affixes[0]);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2, affixes[1]);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3, affixes[2]);
        keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_4, affixes[3]);
        keystone->SetState(ITEM_CHANGED, player);

        if (created)
            player->SendNewItem(keystone, 1, true, false);

        handler->SendSysMessage(Trinity::StringFormat("Mythic Keystone {} for {}: {} ({}) +{}, affixes {}{}", keystone->GetGUID().ToString(), player->GetName(),
            challengeMode->Name[handler->GetSessionDbcLocale()], mapChallengeModeId, level, DescribeAffixes(affixes),
            sMythicPlusMgr->IsSeasonMap(int32(mapChallengeModeId)) ? "" : " (not in the season pool)"));
        return true;
    }

    static bool HandleMythicPlusInfoCommand(ChatHandler* handler)
    {
        MythicPlusSeasonEntry const* season = sMythicPlusMgr->GetSeason();
        DisplaySeasonEntry const* displaySeason = sMythicPlusMgr->GetDisplaySeason();
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ active {}: MythicPlusSeason {} (milestone {}), DisplaySeason {} (season {}), week {}",
            sMythicPlusMgr->IsActive() ? 1 : 0, season ? season->ID : 0, season ? season->MilestoneSeason : 0,
            displaySeason ? displaySeason->ID : 0, sMythicPlusMgr->GetSeasonNumber(), sMythicPlusMgr->GetWeekNumber()));
        handler->SendSysMessage(Trinity::StringFormat("Pool: {}", fmt::format("{}", fmt::join(sMythicPlusMgr->GetSeasonMaps(), " "))));
        handler->SendSysMessage(Trinity::StringFormat("Season affixes: {}", fmt::format("{}", fmt::join(sMythicPlusMgr->GetSeasonAffixes(), " "))));
        std::array<uint32, MAX_KEYSTONE_AFFIXES> const& levels = sMythicPlusMgr->GetAffixLevels();
        handler->SendSysMessage(Trinity::StringFormat("This week (from keystone levels {} {} {} {}): {}", levels[0], levels[1], levels[2], levels[3],
            DescribeAffixes(sMythicPlusMgr->GetWeeklyAffixes())));
        return true;
    }
};

void AddSC_mythicplus_commandscript()
{
    new mythicplus_commandscript();
}
