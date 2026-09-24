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

/* ScriptData
Name: bots_commandscript
%Complete: 100
Comment: Server-side player bot commands (.bots login/logout)
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "BotMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Player.h"
#include "RBAC.h"
#include "StringFormat.h"

using namespace Trinity::ChatCommands;

class bots_commandscript : public CommandScript
{
public:
    bots_commandscript() : CommandScript("bots_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable botsCommandTable =
        {
            { "login",  HandleBotsLoginCommand,  rbac::RBAC_PERM_COMMAND_BOTS_LOGIN,  Console::Yes },
            { "logout", HandleBotsLogoutCommand, rbac::RBAC_PERM_COMMAND_BOTS_LOGOUT, Console::Yes },
            { "invite", HandleBotsInviteCommand, rbac::RBAC_PERM_COMMAND_BOTS_INVITE, Console::No  },
        };

        static ChatCommandTable commandTable =
        {
            { "bots", botsCommandTable },
        };

        return commandTable;
    }

    static bool HandleBotsLoginCommand(ChatHandler* handler, std::string_view botName)
    {
        std::string error;
        if (!sBotMgr->LoginBotByName(std::string(botName), error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        return true;
    }

    static bool HandleBotsLogoutCommand(ChatHandler* handler, std::string_view botName)
    {
        std::string error;
        if (!sBotMgr->LogoutBotByName(std::string(botName), error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        return true;
    }

    static bool HandleBotsInviteCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* player = handler->GetPlayer();
        if (!player)
        {
            handler->SendSysMessage("This command can only be used in-game.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->InviteBotToGroup(player, std::string(botName), error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has been invited and joined your group.", botName));
        return true;
    }
};

void AddSC_bots_commandscript()
{
    new bots_commandscript();
}
