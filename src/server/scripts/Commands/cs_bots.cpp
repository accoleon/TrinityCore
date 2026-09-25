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
#include "BotGearMgr.h"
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
#include <algorithm>
#include <charconv>
#include <map>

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
            { "problems", HandleBotsProblemsCommand, rbac::RBAC_PERM_COMMAND_BOTS_PROBLEMS, Console::Yes },
            { "gear", HandleBotsGearCommand, rbac::RBAC_PERM_COMMAND_BOTS_GEAR, Console::Yes },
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

    /// `.bots gear <botname> [<limit>]` - what the autogear advisor thinks of the
    /// items the bot is carrying (usability, score, the slot it would take and
    /// whether it beats what is equipped there).
    static bool HandleBotsGearCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> limitArg)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot)
        {
            handler->SendSysMessage("No such bot is logged in.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!sBotGearMgr->IsLoaded())
        {
            handler->SendSysMessage("The gear advisor data is not loaded (bot_gear* tables empty?).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 const limit = limitArg.value_or(12);
        std::vector<std::string> lines;
        uint32 usable = 0;
        uint32 upgrades = 0;

        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (!item)
                return ItemSearchCallbackResult::Continue;

            std::string const line = sBotGearMgr->DescribeItem(item, bot);
            if (line.find("not usable") == std::string::npos)
                ++usable;
            if (line.find("UPGRADE") != std::string::npos)
                ++upgrades;

            if (lines.size() < limit)
                lines.push_back(line);

            return ItemSearchCallbackResult::Continue;
        });

        handler->PSendSysMessage("Bot '%s' gear (spec %u): %u item(s) in the bags, %u usable, %u upgrade(s)",
            bot->GetName().c_str(), sBotGearMgr->GetGearSpec(bot), uint32(lines.size()), usable, upgrades);

        for (std::string const& line : lines)
            handler->SendSysMessage(line);

        return true;
    }

    /// Read the limit argument of `.bots problems` ("20", "fixed 50", ...).
    static Optional<uint32> ParseProblemLimit(std::string_view text)
    {
        if (text.empty() || text.size() > 6)
            return {};

        uint32 value = 0;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    /// `.bots problems [open|fixed] [<limit>]` — list the quest-defect ledger
    /// (the work list of quests the server cannot run for a bot).
    static bool HandleBotsProblemsCommand(ChatHandler* handler, Optional<std::string_view> what,
    {
        // Rows read for one command; the ledger is small (tens of rows).
        constexpr uint32 MAX_PROBLEM_ROWS = 200;

        if (what && StringEqualI(*what, "fix"))
        {
            if (!number || !reason)
            {
                handler->SendSysMessage("Usage: .bots problems fix <questId> <reason>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotMgr->MarkQuestProblemFixed(*number, std::string(*reason), error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Quest defect (quest %u, reason '%s') marked fixed; a recurrence is reported as a first sighting again.",
                *number, std::string(*reason).c_str());
            return true;
        }

        bool showFixed = false;
        Optional<uint32> limit = number;
        if (what)
        {
            if (StringEqualI(*what, "fixed"))
                showFixed = true;
            else if (StringEqualI(*what, "open"))
                showFixed = false;
            else
            {
                limit = ParseProblemLimit(*what);
                if (!limit)
                {
                    handler->SetSentErrorMessage(true);
                    return false;
                }
            }
        }

        uint32 const rows_limit = std::min<uint32>(limit.value_or(20), MAX_PROBLEM_ROWS);
        std::vector<BotQuestProblem> const problems = sBotMgr->GetQuestProblems(showFixed, MAX_PROBLEM_ROWS);

        if (problems.empty())
        {
            handler->PSendSysMessage("Quest defect ledger: no %s row(s).", showFixed ? "fixed" : "open");
            return true;
        }

        handler->PSendSysMessage("Quest defect ledger (%s, hottest first; %u row(s)%s):",
            showFixed ? "fixed" : "open", uint32(problems.size()),
            problems.size() >= MAX_PROBLEM_ROWS ? ", capped" : "");

        uint32 shown = 0;
        for (BotQuestProblem const& problem : problems)
        {
            if (shown++ >= rows_limit)
                break;

            std::string detail = problem.Detail;
            if (detail.size() > 80)
                detail = detail.substr(0, 77) + "...";

        }

        // Per-reason summary over the rows that were read, so the biggest gaps
        // are visible without paging.
        std::map<std::string, std::pair<uint32, uint32>> byReason; // reason -> (rows, hits)
        for (BotQuestProblem const& problem : problems)
        {
            auto& entry = byReason[problem.Reason];
            ++entry.first;
            entry.second += problem.Occurrences;
        }

        std::string summary;
        for (auto const& entry : byReason)
            summary += Trinity::StringFormat("{}{} {} row(s)/{} hit(s)", summary.empty() ? "" : "; ",
                entry.first, entry.second.first, entry.second.second);

        handler->PSendSysMessage("By reason: %s", summary.c_str());
        return true;
    }
};

void AddSC_bots_commandscript()
{
    new bots_commandscript();
}
