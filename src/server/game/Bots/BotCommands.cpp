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

#include "GameTables.h"
#include "BotRoutePhase.h"
#include "BotTargetBoard.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotInstanceController.h"
#include "BotGuideMgr.h"
#include "BotRouter.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScript.h"
#include "InstancePackets.h"
#include "BotLfgMgr.h"
#include "CombatManager.h"
#include "GameObject.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotQuestMgr.h"
#include "BotRbac.h"
#include "BotRotationMgr.h"
#include "BotTravelMgr.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
#include "BotWth.h"
#include "BotStageMgr.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Formulas.h"
#include "GridNotifiers.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Loot.h"
#include "MapManager.h"
#include "MoveSpline.h"
#include "Map.h"
#include "CreatureAI.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "TemporarySummon.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "MMapManager.h"
#include "DetourNavMeshQuery.h"
#include "DetourCommon.h"
#include "GridDefines.h"
#include "RaceMask.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <charconv>
#include <cstring>
#include <map>
#include <sstream>
#include "BotCommandHandlers.h"

using namespace Trinity::ChatCommands;

namespace BotCommands
{
    bool WthSend(ChatHandler* handler, std::string_view name, std::string_view verb, std::string_view payload, char const* prefix = BotWth::REQUEST_PREFIX)
    {
        std::string n(name);
        if (!normalizePlayerName(n))
        {
            handler->SendSysMessage("wth: bad player name");
            handler->SetSentErrorMessage(true);
            return false;
        }
        Player* target = ObjectAccessor::FindConnectedPlayerByName(n);
        if (!target)
        {
            handler->SendSysMessage(Trinity::StringFormat("wth: player '{}' is not online", n));
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string error;
        uint32 id = BotWth::SendRequest(target, verb, payload, error, prefix);
        if (!id)
        {
            handler->SendSysMessage(Trinity::StringFormat("wth: {}", error));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("wth req={} -> {} ({})", id, target->GetName(), verb));
        return true;
    }

    // .wth get <player> <query> [args]
    bool HandleWthGetCommand(ChatHandler* handler, std::string_view name, std::string_view query, Tail args)
    {
        return WthSend(handler, name, query, std::string_view(args));
    }

    // .wth eval <player> <lua>
    bool HandleWthEvalCommand(ChatHandler* handler, std::string_view name, Tail lua)
    {
        return WthSend(handler, name, "eval", std::string_view(lua));
    }

    // .wth do <player> <action> [args]  (secure carrier, fixed actions: target <unitOrName>, cleartarget,
    // powerarm, powertrace (mana trace, UnitPower is secret to addon code), spec <index>, placeaction <spell> <slot>,
    // targethealth (the target's health and max health, UnitHealth is secret to addon code), meterreset (clears
    // the damage meter's sessions untainted), uistate (the meter's session count and the recording UI's CVars)
    bool HandleWthDoCommand(ChatHandler* handler, std::string_view name, std::string_view action, Tail args)
    {
        if (action != "target" && action != "cleartarget" && action != "powerarm" && action != "powertrace"
            && action != "spec" && action != "placeaction" && action != "targethealth" && action != "meterreset"
            && action != "uistate")
        {
            handler->SendSysMessage("wth: unknown action (target <unitOrName> | cleartarget | powerarm | powertrace | spec <index> | placeaction <spell> <slot> | targethealth | meterreset | uistate)");
            handler->SetSentErrorMessage(true);
            return false;
        }
        return WthSend(handler, name, action, std::string_view(args), BotWth::SECURE_PREFIX);
    }

    /// `.bots eventlog label [text]` - sets or shows the current event-log run's label.
    bool HandleBotsEventLogLabelCommand(ChatHandler* handler, Tail rest)
    {
        if (!sBotEventLog->Enabled())
        {
            handler->SendSysMessage("event log off");
            return true;
        }
        int64 const runId = sBotEventLog->GetRunId();
        std::string_view t = rest;
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.front()))) t.remove_prefix(1);
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.remove_suffix(1);
        if (t.empty())
        {
            std::string cur = sBotEventLog->GetRunLabel();
            handler->SendSysMessage(fmt::format("event log run {} label {}", runId, cur.empty() ? std::string("(none)") : cur));
            return true;
        }
        bool ok = t.size() <= 64;
        for (char c : t)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-'))
                ok = false;
        if (!ok)
        {
            handler->SendSysMessage("usage: .bots eventlog label [<text>] - 1..64 characters of A-Z a-z 0-9 . _ -");
            return true;
        }
        sBotEventLog->SetRunLabel(std::string(t));
        handler->SendSysMessage(fmt::format("event log run {} label {}", runId, t));
        return true;
    }

    /// `.bots perf` - the last completed BotPerf window, one BOTPERF line per timer.
    bool HandleBotsPerfCommand(ChatHandler* handler)
    {
        if (!BotPerf::IsEnabled())
        {
            handler->SendSysMessage("Bot.Perf.Enable is 0");
            return true;
        }

        std::vector<std::string> const lines = BotPerf::LastWindowLines();
        if (lines.empty())
        {
            handler->SendSysMessage("BotPerf is enabled; no window has completed yet (Bot.Perf.WindowSeconds).");
            return true;
        }

        for (std::string const& line : lines)
            handler->SendSysMessage(line);
        return true;
    }

    /// `.bots view <botname>|off`: the invoking GM's client camera rides the named bot (BotMgr::StartView),
    /// following it onto every map and instance it enters, until `.bots view off` or a logout.
    bool HandleBotsViewCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* observer = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!observer)
            return false;

        if (StringEqualI(botName, "off"))
        {
            ObjectGuid const viewed = sBotMgr->GetViewedBot(observer->GetGUID());
            if (!sBotMgr->StopView(observer))
            {
                handler->SendSysMessage("You view no bot.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            BotEvent("Debug", "view", "stop").Guid(viewed).By("gm").Str("observer", observer->GetName()).Emit();
            handler->PSendSysMessage("Bot view off.");
            return true;
        }

        // A visible or non-GM observer would be a party's target, a leash's member or an instance script's player.
        if (!observer->IsGameMaster())
        {
            handler->SendSysMessage("Bot view needs GM mode (.gm on, .gm visible off).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || bot == observer)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        {
            handler->PSendSysMessage("'%s' is not a bot.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        sBotMgr->StartView(observer, bot->GetGUID());
        BotEvent("Debug", "view", "start").Bot(bot).By("gm").Str("observer", observer->GetName()).Emit();
        handler->PSendSysMessage("Viewing bot '%s' (map %u instance %u).", bot->GetName().c_str(), bot->GetMapId(), bot->GetInstanceId());
        return true;
    }
}

using namespace BotCommands;

class bots_commandscript : public CommandScript
{
public:
    bots_commandscript() : CommandScript("bots_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable botsSimCommandTable =
        {
            { "hazspell", HandleBotsSimHazSpellCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "hazscan", HandleBotsSimHazScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "hazat", HandleBotsSimHazAtCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "turnin", HandleBotsSimTurnInCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
        };

        static ChatCommandTable botsEventLogCommandTable =
        {
            { "label", HandleBotsEventLogLabelCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
        };

        static ChatCommandTable botsRouterCommandTable =
        {
            { "parity", HandleBotsRouterParityCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "plan", HandleBotsRouterPlanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
        };

        static ChatCommandTable botsGuideCommandTable =
        {
            { "cond",     HandleBotsGuideCondCommand,      rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "condstats", HandleBotsGuideCondStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            // Staging verb - put an online questing bot on a guide step (in memory + its cursor save).
            { "stage",    HandleBotsGuideStageCommand,     rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "floor",    HandleBotsGuideFloorCommand,     rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
        };

        static ChatCommandTable botsStuckCommandTable =
        {
            { "", HandleBotsStuckCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "group", HandleBotsStuckGroupCommand, rbac::RBAC_PERM_COMMAND_BOTS_STUCK_GROUP, Console::Yes },
        };

        static ChatCommandTable botsRaidCommandTable =
        {
            { "seat", HandleBotsRaidSeatCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
        };

        static ChatCommandTable botsControllerCommandTable =
        {
            { "strategy", HandleBotsControllerStrategyCommand, rbac::RBAC_PERM_COMMAND_BOTS_CONTROLLER, Console::Yes },
            { "model", HandleBotsControllerModelCommand, rbac::RBAC_PERM_COMMAND_BOTS_CONTROLLER, Console::Yes },
        };

        // `.bots lfg join <character> <dungeonId> [tank|healer|damage]` / `.bots lfg leave <character>` - the finder
        // queue of an online player's character (a client's, a self-bot's), as the client's Find Group sends it.
        static ChatCommandTable botsLfgCommandTable =
        {
            { "join", HandleBotsLfgJoinCommand, rbac::RBAC_PERM_COMMAND_BOTS_LFG, Console::Yes },
            { "leave", HandleBotsLfgLeaveCommand, rbac::RBAC_PERM_COMMAND_BOTS_LFG, Console::Yes },
        };

        static ChatCommandTable botsCommandTable =
        {
            { "controller", botsControllerCommandTable },
            { "lfg", botsLfgCommandTable },
            { "raid", botsRaidCommandTable },
            { "guide", botsGuideCommandTable },
            // `.bots quest <bot> add|complete|reward|remove <questId>` - staging on a named
            // online bot's quest log through the Player quest API (`.quest`'s sequence), never a DB row.
            { "quest", HandleBotsQuestCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "create", HandleBotsCreateCommand, rbac::RBAC_PERM_COMMAND_BOTS_CREATE, Console::Yes },
            // `.bots stage <file>|status` - run a file of `.bots` lines from `Bot.Stage.Dir` on the world update.
            { "stage", HandleBotsStageCommand, rbac::RBAC_PERM_COMMAND_BOTS_STAGE, Console::Yes },
            // `.bots level <bot> <level>` - `.character level` on a named online bot.
            { "level", HandleBotsLevelCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "login",  HandleBotsLoginCommand,  rbac::RBAC_PERM_COMMAND_BOTS_LOGIN,  Console::Yes },
            { "logout", HandleBotsLogoutCommand, rbac::RBAC_PERM_COMMAND_BOTS_LOGOUT, Console::Yes },
            { "delete", HandleBotsDeleteCommand, rbac::RBAC_PERM_COMMAND_BOTS_DELETE, Console::Yes },
            { "invite", HandleBotsInviteCommand, rbac::RBAC_PERM_COMMAND_BOTS_INVITE, Console::Yes },
            { "list",   HandleBotsListCommand,   rbac::RBAC_PERM_COMMAND_BOTS_LIST,   Console::Yes },
            // `.bots stuck [all]` is the questing stalled-bot list; `.bots stuck group ...` is the group stuck ledger.
            { "stuck", botsStuckCommandTable },
            { "target", HandleBotsTargetCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "coverage", HandleBotsCoverageCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "goal",   HandleBotsGoalCommand,   rbac::RBAC_PERM_COMMAND_BOTS_GOAL,   Console::Yes },
            { "rotation", HandleBotsRotationCommand, rbac::RBAC_PERM_COMMAND_BOTS_ROTATION, Console::Yes },
            { "strategy", HandleBotsStrategyCommand, rbac::RBAC_PERM_COMMAND_BOTS_STRATEGY, Console::Yes },
            // Staging verbs for acceptance runs: act on a named online bot, since the
            // console has no selection for `.cast`/`.modify`.
            { "cast", HandleBotsCastCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "knows", HandleBotsKnowsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "traitcheck", HandleBotsTraitCheckCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "dmgmods", HandleBotsDmgModsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "stats", HandleBotsStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "set", HandleBotsSetCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The projected-health heal's staging - a damage rate, an enemy cast bar, a melee.
            { "hurt", HandleBotsHurtCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots kill <bot> [<bot> ...]`: the bots die at once, in one call (forced deaths for a battle res test).
            { "kill", HandleBotsKillCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "enemycast", HandleBotsEnemyCastCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots dummies <bot> <count> [entry] [radius] [seconds] [dmgPct] [healthTimes]`: a pack of rooted enemies around a point
            // in front of the bot, engaged with the bot and its group (a staged area-damage check).
            { "dummies", HandleBotsDummiesCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The console's `.damage` for a HEALTH_PCT staging - an enemy near a bot set to a health percent.
            { "enemyhp", HandleBotsEnemyHpCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots prey <bot> status|table|accept <quest>|use|complete`: one step of a Prey hunt, done by the bot as a client does it.
            { "prey", HandleBotsPreyCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "open", HandleBotsOpenCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "combat", HandleBotsCombatCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The party enemy ability timeline.
            { "timeline", HandleBotsTimelineCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "spec", HandleBotsSpecCommand, rbac::RBAC_PERM_COMMAND_BOTS_SPEC, Console::Yes },
            // `.bots talents <bot> [<build>|clear|list]` - a named talent build (client export string) in
            // place of the spec's build, kept per character until cleared.
            { "talents", HandleBotsTalentsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SPEC, Console::Yes },
            { "problems", HandleBotsProblemsCommand, rbac::RBAC_PERM_COMMAND_BOTS_PROBLEMS, Console::Yes },
            { "gear", HandleBotsGearCommand, rbac::RBAC_PERM_COMMAND_BOTS_GEAR, Console::Yes },
            // The destination is read from the trailing text: the argument list
            // mixes coordinate and named forms, which one argument list cannot
            // express (see the handler).
            { "teleport", HandleBotsTeleportCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            // `.bots difficulty <bot> <DifficultyID>` - the raid difficulty the bot and its group enter a raid at, as the
            // client's raid difficulty menu sets it (staging for a teleport into a raid instance).
            { "difficulty", HandleBotsDifficultyCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            { "unbind", HandleBotsUnbindCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            { "summon", HandleBotsSummonCommand, rbac::RBAC_PERM_COMMAND_BOTS_SUMMON, Console::Yes },
            { "position", HandleBotsPositionCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The surfaces at a point, top-down, with what the core reads on each (read-only).
            { "floors", HandleBotsFloorsCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            { "wmoscan", HandleBotsWmoScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The two-way eye-height sight test between two points, per direction and per collision kind (read-only).
            { "eyes", HandleBotsEyesCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The under-the-world scan of the roster (read-only) and the exact-point staging teleport.
            { "underworld", HandleBotsUnderworldCommand, rbac::RBAC_PERM_COMMAND_BOTS_UNDERWORLD, Console::Yes },
            // Staging - drive the routed hop's mount + MoveToArriving to a point, with a collision sample.
            { "moveto", HandleBotsMoveToCommand, rbac::RBAC_PERM_COMMAND_BOTS_PLACE, Console::Yes },
            { "place", HandleBotsPlaceCommand, rbac::RBAC_PERM_COMMAND_BOTS_PLACE, Console::Yes },
            // Stage a raid target icon on a creature of the bot's party map.
            { "mark", HandleBotsMarkCommand, rbac::RBAC_PERM_COMMAND_BOTS_MARK, Console::Yes },
            // The invoking GM's camera rides a bot (`Player::SetViewpoint`), across the bot's map changes.
            { "view", HandleBotsViewCommand, rbac::RBAC_PERM_COMMAND_BOTS_VIEW, Console::No },
            { "save", HandleBotsSaveCommand, rbac::RBAC_PERM_COMMAND_BOTS_SAVE, Console::Yes },
            // Clear a guide-step stop (`bot_stopped`) - the bot is auto-loginable again.
            // Per-bot pool mode, auto or staged.
            { "mode", HandleBotsModeCommand, rbac::RBAC_PERM_COMMAND_BOTS_MODE, Console::Yes },
            { "resume", HandleBotsResumeCommand, rbac::RBAC_PERM_COMMAND_BOTS_RESUME, Console::Yes },
            { "self", HandleBotsSelfCommand, rbac::RBAC_PERM_COMMAND_BOTS_SELF, Console::Yes },
            { "chromietime", HandleBotsChromieTimeCommand, rbac::RBAC_PERM_COMMAND_BOTS_CHROMIE_TIME, Console::Yes },
            { "scaling", HandleBotsScalingCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "lootscale", HandleBotsLootScaleCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "dungeon", HandleBotsDungeonCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "atboss", HandleBotsAtBossCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "afterboss", HandleBotsAfterBossCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "navlinks", HandleBotsNavLinksCommand, rbac::RBAC_PERM_COMMAND_BOTS_NAVLINKS, Console::Yes },
            { "encounter", HandleBotsEncounterCommand, rbac::RBAC_PERM_COMMAND_BOTS_NAVLINKS, Console::Yes },
            { "give", HandleBotsGiveCommand, rbac::RBAC_PERM_COMMAND_BOTS_GIVE, Console::Yes },
            { "rest", HandleBotsRestCommand, rbac::RBAC_PERM_COMMAND_BOTS_REST, Console::Yes },
            { "aura", HandleBotsAuraCommand, rbac::RBAC_PERM_COMMAND_BOTS_AURA, Console::Yes },
            { "perf", HandleBotsPerfCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkcheck", HandleBotsWalkCheckCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkstats", HandleBotsWalkStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkprobe", HandleBotsWalkProbeCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            // Dry run of TryFlyTo's flight plan (read-only).
            { "flyplan", HandleBotsFlyPlanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "navpath", HandleBotsNavPathCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "liquidscan", HandleBotsLiquidScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "unitpos", HandleBotsUnitPosCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "widepath", HandleBotsWidePathCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "islandreload", HandleBotsIslandReloadCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            // The hazard probe's own namespace: it answers "what would the
            // ground half do with this" without a fight. It reuses `.bots
            // scaling`'s permission on purpose - that is the other read-only
            // diagnostic, and it is already in `auth.rbac_permissions`, so the
            // probe needs no auth migration (the console, which is how it is
            // driven, bypasses RBAC entirely).
            { "sim", botsSimCommandTable },
            { "router", botsRouterCommandTable },
            { "eventlog", botsEventLogCommandTable },
        };

        static ChatCommandTable wthCommandTable =
        {
            { "get",  HandleWthGetCommand,  rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
            { "eval", HandleWthEvalCommand, rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
            { "do",    HandleWthDoCommand,    rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
        };

        static ChatCommandTable commandTable =
        {
            { "bots", botsCommandTable },
            { "wth", wthCommandTable },
        };

        return commandTable;
    }
};

void AddSC_bots_commandscript()
{
    new bots_commandscript();
}
