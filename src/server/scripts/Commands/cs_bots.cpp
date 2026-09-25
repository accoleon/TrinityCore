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
#include "BotPoolMgr.h"
#include "BotRotationMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Config.h"
#include "Player.h"
#include "RBAC.h"
#include "RaceMask.h"
#include "StringFormat.h"
#include "Util.h"
#include "WorldSession.h"

using namespace Trinity::ChatCommands;

class bots_commandscript : public CommandScript
{
public:
    bots_commandscript() : CommandScript("bots_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable botsCommandTable =
        {
            { "create", HandleBotsCreateCommand, rbac::RBAC_PERM_COMMAND_BOTS_CREATE, Console::Yes },
            { "login",  HandleBotsLoginCommand,  rbac::RBAC_PERM_COMMAND_BOTS_LOGIN,  Console::Yes },
            { "logout", HandleBotsLogoutCommand, rbac::RBAC_PERM_COMMAND_BOTS_LOGOUT, Console::Yes },
            { "invite", HandleBotsInviteCommand, rbac::RBAC_PERM_COMMAND_BOTS_INVITE, Console::No  },
            { "list",   HandleBotsListCommand,   rbac::RBAC_PERM_COMMAND_BOTS_LIST,   Console::Yes },
            { "goal",   HandleBotsGoalCommand,   rbac::RBAC_PERM_COMMAND_BOTS_GOAL,   Console::Yes },
            { "rotation", HandleBotsRotationCommand, rbac::RBAC_PERM_COMMAND_BOTS_ROTATION, Console::Yes },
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

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is logging in (roster: enabled).", botName));
        return true;
    }

    static bool HandleBotsCreateCommand(ChatHandler* handler, std::string_view botName,
        Optional<uint8> raceArg, Optional<uint8> classArg, Optional<uint8> genderArg)
    {
        uint8 const race = raceArg.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN)));
        uint8 const charClass = classArg.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Class", CLASS_WARRIOR)));
        uint8 const gender = genderArg.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE)));
        bool const useNPE = sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false);

        // `.bots create random` draws an unused name from the client's
        // NameGen.db2 data (the character-creation randomize button), so a
        // handful of bots can be created without hand-picking names.
        std::string name(botName);
        if (StringEqualI(name, "random") || name == "-" || name == "?")
        {
            name = sBotMgr->GenerateBotName(race, gender);
            if (name.empty())
            {
                handler->SendSysMessage("Could not generate a free random name for that race/gender.");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }

        std::string error;
        BotCreationResult result = sBotMgr->CreateBot(name, race, charClass, gender, useNPE, error);
        if (!result.Ok())
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (result.Created)
            handler->SendSysMessage(Trinity::StringFormat("Created bot '{}' (guid {}) on game account {}.",
                name, result.Guid.ToString(), result.GameAccountName));
        else
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' already exists (guid {}) on game account {}.",
                name, result.Guid.ToString(), result.GameAccountName));
        return true;
    }

    static bool HandleBotsListCommand(ChatHandler* handler)
    {
        BotPoolStatus const pool = sBotPoolMgr->GetStatus();
        handler->PSendSysMessage("Bot pool: %s, %u enabled of %u rostered, %u online, %u loading (Bot.AutoLogin.Min = %u, Max = %u).",
            pool.Active ? "active" : "inactive", pool.Enabled, pool.RosterSize, pool.Online, pool.Pending, pool.Min, pool.Max);

        std::vector<BotInfo> bots = sBotMgr->GetBotInfos();
        if (bots.empty())
        {
            handler->SendSysMessage("No bots are currently logged in.");
            return true;
        }

        handler->PSendSysMessage("Logged-in bots (%u):", uint32(bots.size()));
        for (BotInfo const& bot : bots)
            handler->PSendSysMessage("| %-14.14s | %-24.24s | %-12.12s | %-10.10s | %-12.12s | %-28.28s | %s |",
                bot.Name.c_str(), bot.Guid.ToString().c_str(), bot.GameAccountName.c_str(),
                GetBotGoalName(bot.Goal), BotRotationMgr::GetSpecName(bot.RotationSpec).c_str(),
                bot.Frontier.c_str(), bot.InWorld ? "in world" : "loading");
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

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has been logged out and parked (the auto-login pool will leave it offline; `.bots login` brings it back).", botName));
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

    static bool HandleBotsGoalCommand(ChatHandler* handler, std::string_view botName, std::string_view goalName)
    {
        Optional<BotGoal> goal = ParseBotGoal(std::string(goalName));
        if (!goal)
        {
            handler->SendSysMessage("Unknown goal. Valid goals: none, leveling, questing, raiding, dungeoning, pvping.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->SetBotGoalByName(std::string(botName), *goal, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' goal set to '{}'.", botName, GetBotGoalName(*goal)));
        return true;
    }

    static bool HandleBotsRotationCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Invalid character name.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalized);
        if (!entry)
        {
            handler->SendSysMessage(Trinity::StringFormat("No character named '{}' exists.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* bot = nullptr;
        if (WorldSession* session = sBotMgr->GetBotSession(entry->Guid))
            bot = session->GetPlayer();

        if (!specArg)
        {
            uint32 const spec = bot ? sBotRotationMgr->GetRotationSpec(bot)
                                    : sBotRotationMgr->GetRotationSpecForClass(entry->Guid, entry->Class, entry->Level);
            handler->PSendSysMessage("Bot '%s' rotation: %s.", normalized.c_str(), BotRotationMgr::GetSpecName(spec).c_str());
            return true;
        }

        std::string error;
        Optional<uint32> spec = sBotRotationMgr->ParseRotationSpec(*specArg, bot, error);
        if (!spec)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (sBotMgr->SetBotRotationByName(normalized, *spec, error))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' rotation set to '{}'.",
                botName, *spec ? BotRotationMgr::GetSpecName(*spec) : "auto"));
            return true;
        }

        handler->SendSysMessage(error);
        handler->SetSentErrorMessage(true);
        return false;
    }
};

void AddSC_bots_commandscript()
{
    new bots_commandscript();
}
