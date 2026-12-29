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
// Bot commands: groups, the finder, dungeon runs and their controller.

#include "GameTables.h"
#include "BotRoutePhase.h"
#include "BotPullerOrders.h"
#include "BotStrikeOrder.h"
#include "BotConfig.h"
#include "BotTargetBoard.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotDungeonMgr.h"
#include "BotInstanceController.h"
#include "BotEncounter.h"
#include "BotGuideMgr.h"
#include "BotRouter.h"
#include "BotGuideCondition.h"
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
#include "BotOutputModel.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
#include "BotGroupStuckMgr.h"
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
    // .bots stage <file> | check <file> | status | save <file> <char>[,...] [as <Name>[,...]]
    bool HandleBotsStageCommand(ChatHandler* handler, Tail tail)
    {
        std::string_view const arg = tail;
        if (arg == "status")
        {
            for (std::string const& line : sBotStageMgr->Status())
                handler->SendSysMessage(line);
            return true;
        }
        if (arg.starts_with("save ") || arg == "save")
        {
            std::string error, started;
            if (!sBotStageMgr->StartSave(std::string(arg.substr(std::min<size_t>(arg.size(), 5))), error, started))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->SendSysMessage(started);
            return true;
        }
        if (arg.starts_with("check ") || arg == "check")
        {
            std::vector<std::string> lines;
            bool const ok = sBotStageMgr->Check(std::string(arg.substr(std::min<size_t>(arg.size(), 6))), lines);
            for (std::string const& line : lines)
                handler->SendSysMessage(line);
            if (!ok)
                handler->SetSentErrorMessage(true);
            return ok;
        }

        std::string error, started;
        if (!sBotStageMgr->Start(std::string(arg), error, started))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(started);
        return true;
    }

    // `.bots raid seat <Name>[,<Name>...] <subgroup 1-8>` - moves the named members of one raid group into a
    // subgroup, each swapping places with a member of that subgroup who is not named; prints the subgroup table.
    // `.bots controller strategy [auto|boss|split] [instanceId]`: the walking-add strategy the target lane uses on an
    // instance's controller (every controller when no instance is named; with no mode, each one's current setting): auto
    // lets the projection decide, boss forces boss-through, split forces the add split.
    bool HandleBotsControllerStrategyCommand(ChatHandler* handler, Optional<std::string_view> mode, Optional<uint32> instanceId)
    {
        Optional<BotTargetBoard::Forced> force;
        if (mode)
        {
            if (*mode == "auto")
                force = BotTargetBoard::Forced::Auto;
            else if (*mode == "boss")
                force = BotTargetBoard::Forced::Boss;
            else if (*mode == "split")
                force = BotTargetBoard::Forced::Split;
            else
            {
                handler->SendSysMessage("Usage: .bots controller strategy [auto|boss|split] [instanceId]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        auto name = [](BotTargetBoard::Forced value)
        {
            return value == BotTargetBoard::Forced::Boss ? "boss" : value == BotTargetBoard::Forced::Split ? "split" : "auto";
        };
        uint32 count = 0;
        for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
        {
            if (instanceId && controller->GetInstanceId() != *instanceId)
                continue;
            BotInstanceController::Lock const lock(*controller);
            if (!lock.Owns())
                continue;
            if (force)
                controller->TargetBoard().Force = *force;
            handler->PSendSysMessage("Controller strategy: instance %u map %u: %s", controller->GetInstanceId(), controller->GetMapId(),
                name(controller->TargetBoard().Force));
            ++count;
        }
        handler->PSendSysMessage("Controller strategy: %u instance(s)%s", count, force ? " set" : "");
        return true;
    }

    // `.bots controller model [reload | <bot>]`: the learned output tables' row counts (`reload` re-reads them first); with a
    // bot's name, its damage and healing projection with the row each came from.
    bool HandleBotsControllerModelCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        if (what && StringEqualI(*what, "reload"))
            sBotOutputModel->Load();
        else if (what)
        {
            Player* const bot = FindStagedBot(handler, *what);
            if (!bot)
                return false;
            auto line = [&](char const* kind, BotOutputModel::Projection const& p)
            {
                handler->PSendSysMessage("Output model: %s %s spec %u build '%s' x %.1f -> %.0f/s (spread %.0f, %s)", bot->GetName().c_str(), kind,
                    uint32(bot->GetPrimarySpecialization()), BotOutputModel::Store::BuildKeyOf(bot).c_str(), p.X, p.Rate, p.Spread, p.Source);
            };
            line("damage", sBotOutputModel->Damage(bot));
            line("healing", sBotOutputModel->Healing(bot));
        }
        handler->PSendSysMessage("Output model: %u damage rows, %u healing rows, %u rite rows", uint32(sBotOutputModel->DamageRows()),
            uint32(sBotOutputModel->HealingRows()), uint32(sBotOutputModel->RiteRows()));
        return true;
    }

    bool HandleBotsRaidSeatCommand(ChatHandler* handler, std::string_view names, uint8 subgroup)
    {
        if (subgroup < 1 || subgroup > MAX_RAID_SUBGROUPS)
        {
            handler->SendSysMessage("The subgroup is 1-8.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::vector<Player*> seats;
        Group* group = nullptr;
        for (std::string_view name : Trinity::Tokenize(names, ',', false))
        {
            Player* bot = FindStagedBot(handler, name);
            if (!bot)
                return false;
            if (!bot->GetGroup() || !bot->GetGroup()->isRaidGroup() || (group && bot->GetGroup() != group))
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not in the same raid group.", bot->GetName()));
                handler->SetSentErrorMessage(true);
                return false;
            }
            group = bot->GetGroup();
            seats.push_back(bot);
        }
        if (!group)
            return false;

        uint8 const target = uint8(subgroup - 1);
        for (Player* bot : seats)
        {
            uint8 const from = group->GetMemberGroup(bot->GetGUID());
            if (from == target)
                continue;
            ObjectGuid displaced;
            for (Group::MemberSlot const& slot : group->GetMemberSlots())
            {
                if (slot.group != target)
                    continue;
                bool const named = std::any_of(seats.begin(), seats.end(), [&](Player const* seat) { return seat->GetGUID() == slot.guid; });
                if (!named)
                {
                    displaced = slot.guid;
                    break;
                }
            }
            if (displaced.IsEmpty())
            {
                handler->SendSysMessage(Trinity::StringFormat("Subgroup {} holds only named members; '{}' stays in subgroup {}.", subgroup, bot->GetName(), from + 1));
                handler->SetSentErrorMessage(true);
                return false;
            }
            group->SwapMembersGroups(bot->GetGUID(), displaced);
            TC_LOG_INFO("bots", "Raid seat: {} moved subgroup {} -> {}, swapped with {}", bot->GetName(), from + 1, subgroup, displaced.ToString());
        }

        for (uint8 sub = 0; sub < MAX_RAID_SUBGROUPS; ++sub)
        {
            std::string line;
            for (Group::MemberSlot const& slot : group->GetMemberSlots())
                if (slot.group == sub)
                    line += (line.empty() ? "" : ", ") + slot.name;
            if (!line.empty())
                handler->SendSysMessage(Trinity::StringFormat("Subgroup {}: {}", sub + 1, line));
        }
        return true;
    }

    bool HandleBotsStuckCommand(ChatHandler* handler, Optional<std::string_view> mode)
    {
        bool const all = mode && *mode == "all";
        uint32 levelLimit = 0, stepLimit = 0;
        std::vector<BotQuestMgr::StuckInfo> infos = sBotQuestMgr->GetStuckInfos(levelLimit, stepLimit);
        std::erase_if(infos, [all](BotQuestMgr::StuckInfo const& i) { return !all && !i.LevelStalled && !i.StepStalled; });
        std::ranges::sort(infos, [](BotQuestMgr::StuckInfo const& a, BotQuestMgr::StuckInfo const& b) { return a.LevelMinutes > b.LevelMinutes; });
        handler->PSendSysMessage("Stuck bots (level>%u min step>%u min): %u %s",
            levelLimit, stepLimit, uint32(infos.size()), all ? "eligible" : "flagged");
        for (BotQuestMgr::StuckInfo const& i : infos)
            handler->PSendSysMessage("%s%s level %u, %u min at level, guide %s step %u, step dwell %u min",
                (i.LevelStalled || i.StepStalled) ? "[stuck] " : "", i.Name.c_str(), uint32(i.Level),
                i.LevelMinutes, i.GuideKey.c_str(), i.Step, i.DwellMinutes);
        return true;
    }

    // .bots invite <bot> [<leader>]: in game the invoking player invites; from the console an online bot named <leader> invites, through the same invite path.
    bool HandleBotsInviteCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> leaderName)
    {
        Player* player = handler->GetSession() ? handler->GetPlayer() : nullptr;
        if (leaderName)
        {
            player = ObjectAccessor::FindConnectedPlayerByName(*leaderName);
            if (!player)
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", *leaderName));
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        if (!player)
        {
            handler->SendSysMessage("Usage from the console: .bots invite <bot> <leader> (the leader is an online character).");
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

    // .bots timeline <player>: the party's current enemy ability timeline - every entry's fields,
    // each member's survival projection and deliverable healing - as one Server.log line (and the reply).
    bool HandleBotsTimelineCommand(ChatHandler* handler, std::string_view playerName)
    {
        Player* player = ObjectAccessor::FindConnectedPlayerByName(playerName);
        if (!player)
        {
            handler->SendSysMessage(Trinity::StringFormat("Player '{}' is not online.", playerName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        ObjectGuid const key = player->GetGroup() ? player->GetGroup()->GetGUID() : player->GetGUID();
        std::string const text = sBotTimeline->Describe(sBotTimeline->ListsFor(key), GameTime::GetGameTimeMS());
        TC_LOG_INFO("bots", "{} (party of '{}')", text, player->GetName());
        handler->SendSysMessage(text);
        return true;
    }

    Optional<uint32> ParseProblemLimit(std::string_view text)
    {
        if (text.empty() || text.size() > 6)
            return {};

        uint32 value = 0;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    /// `.bots encounter [dump|reload]` - every encounter policy the bots fight by, field by field; `reload` re-reads the
    /// guide tables (`bot_encounter` and its rule tables) first.
    bool HandleBotsEncounterCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        std::string_view const subcommand = what ? *what : "dump";
        if (!StringEqualI(subcommand, "dump") && !StringEqualI(subcommand, "reload"))
        {
            handler->SendSysMessage("Usage: .bots encounter [dump | reload]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (StringEqualI(subcommand, "reload"))
            BotEncounter::LoadPolicies(true);
        std::vector<BotEncounter::Policy> const& policies = BotEncounter::Policies();
        handler->PSendSysMessage("%u encounter policies", uint32(policies.size()));
        for (BotEncounter::Policy const& policy : policies)
            for (std::string const& line : BotEncounter::DumpPolicy(policy))
                handler->SendSysMessage(line);
        return true;
    }

    /// `.bots stuck group [open|fixed] [<limit>]` — list the group stuck ledger (the
    /// work list of parties that stopped making progress inside an instance).
    /// `.bots stuck group fix <mapId> <classification> <detail>` — mark one stuck kind
    /// fixed (a row stays as history).
    /// `.bots stuck group decide <mapId> <classification> <detail> <decision>` — record
    /// what an operator concluded about a stuck kind (BotMgr's vocabulary), which
    /// is independent of `fixed`.
    bool HandleBotsStuckGroupCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> classification, Optional<std::string_view> detail,
        Optional<std::string_view> decision)
    {
        // Rows read for one command; the ledger is small (tens of rows).
        constexpr uint32 MAX_GROUP_STUCK_ROWS = 200;

        if (what && StringEqualI(*what, "fix"))
        {
            if (!number || !classification || !detail)
            {
                handler->SendSysMessage("Usage: .bots stuck group fix <mapId> <classification> <detail>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotGroupStuckMgr->MarkGroupStuckFixed(*number, std::string(*classification), std::string(*detail), error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Group stuck (map %u, classification '%.*s', detail '%.*s') marked fixed; the row stays as history.",
                *number, int(classification->size()), classification->data(), int(detail->size()), detail->data());
            return true;
        }

        if (what && StringEqualI(*what, "decide"))
        {
            if (!number || !classification || !detail || !decision)
            {
                handler->SendSysMessage("Usage: .bots stuck group decide <mapId> <classification> <detail> <decision>");
                handler->PSendSysMessage("Decisions: %s.", BotMgr::GetProblemDecisionNames().c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotGroupStuckMgr->SetGroupStuckDecision(*number, std::string(*classification), std::string(*detail), *decision, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Group stuck (map %u, classification '%.*s', detail '%.*s') is now '%.*s' (fixed is unchanged).",
                *number, int(classification->size()), classification->data(), int(detail->size()), detail->data(),
                int(decision->size()), decision->data());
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
                    handler->SendSysMessage("Usage: .bots stuck group [open|fixed] [<limit>] | .bots stuck group fix <mapId> <classification> <detail> | .bots stuck group decide <mapId> <classification> <detail> <decision>");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
            }
        }

        uint32 const rows_limit = std::min<uint32>(limit.value_or(20), MAX_GROUP_STUCK_ROWS);
        std::vector<BotGroupStuckRow> const rows = sBotGroupStuckMgr->GetStuckRows(showFixed, MAX_GROUP_STUCK_ROWS);

        if (rows.empty())
        {
            handler->PSendSysMessage("Group stuck ledger: no %s row(s).", showFixed ? "fixed" : "open");
            return true;
        }

        handler->PSendSysMessage("Group stuck ledger (%s, hottest first; %u row(s)%s):",
            showFixed ? "fixed" : "open", uint32(rows.size()),
            rows.size() >= MAX_GROUP_STUCK_ROWS ? ", capped" : "");

        uint32 shown = 0;
        for (BotGroupStuckRow const& row : rows)
        {
            if (shown++ >= rows_limit)
                break;

            std::string context = row.Context;
            // The durable closure proof, when the row carries one, exactly as
            // `.bots problems` shows it.
            if (!row.Proof.empty())
            {
                std::string const proof = row.Proof.size() > 60
                    ? row.Proof.substr(0, 57) + "..." : row.Proof;
                context += " | PROOF: " + proof;
            }
            if (context.size() > 120)
                context = context.substr(0, 117) + "...";

            handler->PSendSysMessage("| %-6u | %-14.14s | %-16.16s | %2u | %-11.11s | %s | %s",
                row.MapId, row.Classification.c_str(), row.Detail.c_str(), row.Occurrences,
                row.Decision.c_str(), row.LastSeen.c_str(), context.c_str());
        }

        // Per-classification summary over the rows that were read, so the biggest
        // gaps are visible without paging.
        std::map<std::string, std::pair<uint32, uint32>> byClass; // classification -> (rows, hits)
        for (BotGroupStuckRow const& row : rows)
        {
            auto& entry = byClass[row.Classification];
            ++entry.first;
            entry.second += row.Occurrences;
        }

        std::string summary;
        for (auto const& entry : byClass)
            summary += Trinity::StringFormat("{}{} {} row(s)/{} hit(s)", summary.empty() ? "" : "; ",
                entry.first, entry.second.first, entry.second.second);

        handler->PSendSysMessage("By classification: %s", summary.c_str());
        return true;
    }

    /// `.bots mark <botname> <icon> <creature spawn guid|clear>`: set or clear a raid target icon
    /// on the named bot's group, as the command issuer (Empty from the console). Icon = 0-7 or its name.
    bool HandleBotsDifficultyCommand(ChatHandler* handler, std::string_view botName, uint32 difficultyId)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;

        DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(difficultyId);
        if (!difficulty || difficulty->InstanceType != MAP_RAID)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a raid difficulty.", difficultyId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        bot->SetRaidDifficultyID(Difficulty(difficultyId));
        Group* group = bot->GetGroup();
        if (group)
            group->SetRaidDifficultyID(Difficulty(difficultyId));

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' raid difficulty {} ({}){}.", bot->GetName(), difficultyId,
            difficulty->Name[DEFAULT_LOCALE], group ? ", its group's too" : ""));
        return true;
    }

    /// `.bots unbind <botname> [<mapId>]`: the console's `.instance unbind` for a bot - its instance locks (all, or the
    /// map's) are reset, so its next entry makes a fresh instance. A bot that leads its group (or has none) first resets
    /// its instances as a player does (CMSG_RESET_INSTANCES): an empty instance still loaded holds its lock in use.
    bool HandleBotsUnbindCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> mapId)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string resetNote = "no instance reset (not the group's leader)";
        if (!bot->GetGroup() || bot->GetGroup()->IsLeader(bot->GetGUID()))
        {
            WorldPackets::Instance::ResetInstances packet{ WorldPacket(CMSG_RESET_INSTANCES) };
            bot->GetSession()->HandleResetInstancesOpcode(packet);
            resetNote = "instances reset through CMSG_RESET_INSTANCES";
        }
        std::vector<InstanceLock const*> reset;
        std::vector<InstanceLock const*> kept;
        sInstanceLockMgr.ResetInstanceLocksForPlayer(bot->GetGUID(), mapId, {}, &reset, &kept);
        std::string list;
        for (InstanceLock const* lock : reset)
            list += Trinity::StringFormat(" map {} difficulty {} instance {};", lock->GetMapId(), uint32(lock->GetDifficultyId()), lock->GetInstanceId());
        // A lock in use belongs to an instance still loaded. An empty one is expired now (its unload follows on the map's
        // next update), so the next `.bots unbind` resets the lock.
        std::string keptList;
        for (InstanceLock const* lock : kept)
        {
            std::string state = "players inside";
            if (InstanceMap* instance = sMapMgr->FindMap(lock->GetMapId(), lock->GetInstanceId()) ? sMapMgr->FindMap(lock->GetMapId(), lock->GetInstanceId())->ToInstanceMap() : nullptr)
            {
                if (!instance->HavePlayers())
                    state = instance->Reset(InstanceResetMethod::Expire) == InstanceResetResult::Success ? "empty, expired: unbind again" : "empty, reset refused";
            }
            else
                state = "not loaded";
            keptList += Trinity::StringFormat(" map {} difficulty {} instance {} ({});", lock->GetMapId(), uint32(lock->GetDifficultyId()), lock->GetInstanceId(), state);
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}; unbound {} lock(s):{} kept {}:{}", bot->GetName(), resetNote, reset.size(), list, kept.size(), keptList));
        return true;
    }

    bool HandleBotsMarkCommand(ChatHandler* handler, std::string_view botName, std::string_view iconArg, std::string_view targetArg)
    {
        static char const* const iconNames[TARGET_ICONS_COUNT] = { "Star", "Circle", "Diamond", "Triangle", "Moon", "Square", "Cross", "Skull" };

        auto refuse = [&](std::string const& text)
        {
            handler->SendSysMessage(text);
            handler->SetSentErrorMessage(true);
            return false;
        };

        int icon = -1;
        for (int i = 0; i < TARGET_ICONS_COUNT; ++i)
            if (StringEqualI(iconArg, iconNames[i]) || iconArg == std::to_string(i))
                icon = i;
        if (icon < 0)
            return refuse("Unknown icon '" + std::string(iconArg) + "' (0-7: Star Circle Diamond Triangle Moon Square Cross Skull).");

        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
            return refuse("Bot '" + std::string(botName) + "' is not online.");

        Group* group = bot->GetGroup();
        if (!group)
            return refuse("Bot '" + std::string(botName) + "' is in no group.");

        ObjectGuid const issuer = handler->GetSession() && handler->GetSession()->GetPlayer()
            ? handler->GetSession()->GetPlayer()->GetGUID() : ObjectGuid::Empty;

        if (StringEqualI(targetArg, "clear"))
        {
            group->SetTargetIcon(uint8(icon), ObjectGuid::Empty, issuer);
            BotEvent("Combat", "target", "mark").Bot(bot).By("gm").UInt("icon", icon).Bool("cleared", true).Emit();
            handler->PSendSysMessage("Group of '%s': %s mark cleared.", std::string(botName).c_str(), iconNames[icon]);
            return true;
        }

        Optional<uint64> const spawnId = Trinity::StringTo<uint64>(targetArg);
        Creature* creature = spawnId ? bot->GetMap()->GetCreatureBySpawnId(*spawnId) : nullptr;
        if (!creature)
            return refuse("Creature spawn '" + std::string(targetArg) + "' not found on map " + std::to_string(bot->GetMapId()) + ".");

        group->SetTargetIcon(uint8(icon), creature->GetGUID(), issuer);
        BotEvent("Combat", "target", "mark").Bot(bot).By("gm").UInt("icon", icon).Bool("cleared", false)
            .UInt("entry", creature->GetEntry()).Str("spawn", targetArg).Emit();
        handler->PSendSysMessage("Group of '%s': %s mark set on '%s' (entry %u, spawn %s).", std::string(botName).c_str(),
            iconNames[icon], creature->GetName().c_str(), creature->GetEntry(), std::string(targetArg).c_str());
        return true;
    }

    /// `.bots dungeon [status|plan <name>|fill <name>|gathermax <character> <creatures>|carry <character> <on|off>]` - the Dungeon Finder
    /// state of the bot party *and* of the real players waiting in it.
    ///
    /// `status` (the default) prints the effective config, each logged-in bot's
    /// LFG state / roles / dungeon / proposal and which bots `BotLfgMgr` owns,
    /// then, per waiting real player, the manager's own computation: what the
    /// wait resolved to, the dungeon a fill would queue for, what it still needs,
    /// the bots already queued for it, the ones it would queue now and - when the
    /// fill is short - why (`LFGMgr::JoinLfg` refuses silently, so the reason is
    /// the only diagnostic there is).
    ///
    /// `plan <name>` computes the same for one named player and queues nothing;
    /// `fill <name>` computes it and queues the chosen bots. Both accept a bot as
    /// the name on purpose: with no client session in the stack, a bot queued
    /// through the self-queue half is the only way to exercise the composition
    /// math and the candidate selection against a real queue entry.
    /// `.bots atboss <member> [<data id> <count>] [<encounter>]`: a boss test's staging. The member's party is put at its
    /// instance's next boss with the trash on the way killed (`BotStageMgr::StageAtBoss`); with a DungeonEncounter id, at that
    /// boss with the ones before it killed as a stage file's `cleared` line kills them, a running Mythic Keystone's too. With a
    /// data id the instance script's `SetData(id, n)` runs for n = 1..count (an instance's own progress before that boss, such
    /// as Den of Nalorakk's offerings: `SetData(10, spawn)` per offering gathered).
    bool HandleBotsAtBossCommand(ChatHandler* handler, std::string_view name, Optional<uint32> first, Optional<uint32> second, Optional<uint32> third)
    {
        Player* leader = ObjectAccessor::FindConnectedPlayerByName(std::string(name));
        if (!leader || !leader->IsInWorld())
        {
            handler->PSendSysMessage("atboss: no player named '%s' is in the world.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        // One number is the target, two the data id and its count, three both.
        uint32 const target = third ? *third : (first && !second ? *first : 0);
        Optional<std::pair<uint32, uint32>> data;
        if (first && second)
            data.emplace(*first, *second);
        std::string reply;
        bool const ok = sBotStageMgr->StageAtBoss(leader, target, data, reply);
        BotEvent("Debug", "stage", "atboss").Bot(leader).By("gm").Bool("ok", ok).UInt("target", target).Str("reply", reply).Emit();
        handler->PSendSysMessage("atboss %s: %s%s", leader->GetName().c_str(), ok ? "" : "FAILED: ", reply.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    /// `.bots afterboss <member> <encounter>`: the member's party stands where that boss (a DungeonEncounter id) died, with it
    /// and the bosses before it killed, a running Mythic Keystone's too, and plays on toward the next one
    /// (`BotStageMgr::StageAfterBoss`).
    bool HandleBotsAfterBossCommand(ChatHandler* handler, std::string_view name, uint32 encounter)
    {
        Player* const leader = ObjectAccessor::FindConnectedPlayerByName(std::string(name));
        if (!leader || !leader->IsInWorld())
        {
            handler->PSendSysMessage("afterboss: no player named '%s' is in the world.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string reply;
        bool const ok = sBotStageMgr->StageAfterBoss(leader, encounter, reply);
        BotEvent("Debug", "stage", "afterboss").Bot(leader).By("gm").Bool("ok", ok).UInt("target", encounter).Str("reply", reply).Emit();
        handler->PSendSysMessage("afterboss %s: %s%s", leader->GetName().c_str(), ok ? "" : "FAILED: ", reply.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    /// One waiting player's fill computation, as `.bots dungeon status` prints it.
    void PrintFillPlan(ChatHandler* handler, BotLfgFillPlan const& plan)
    {
        std::string const selected = plan.SelectedDungeonId
            ? Trinity::StringFormat("{}{}", plan.SelectedDungeonId, plan.SelectedIsRandom ? " (random)" : "")
            : std::string("none");
        handler->PSendSysMessage("| %-14.14s | %-24.24s | %-14.14s | %-10.10s | selected %s |",
            plan.HumanName.c_str(), plan.HumanGuid.ToString().c_str(), BotLfgMgr::LfgStateName(plan.HumanState),
            plan.HumanRoles ? lfg::GetRolesString(plan.HumanRoles) : "-", selected.c_str());

        if (!plan.ResolvedDungeons.empty())
        {
            std::string resolved;
            uint32 shown = 0;
            for (uint32 dungeonId : plan.ResolvedDungeons)
            {
                if (shown == 12)
                {
                    resolved.append(Trinity::StringFormat(", ... ({} total)", uint32(plan.ResolvedDungeons.size())));
                    break;
                }
                if (!resolved.empty())
                    resolved.append(", ");
                resolved.append(Trinity::StringFormat("{}", dungeonId));
                ++shown;
            }

            handler->PSendSysMessage("    the wait resolved to %u dungeon(s): %s", uint32(plan.ResolvedDungeons.size()), resolved.c_str());
        }

        if (plan.TargetDungeonId)
            handler->PSendSysMessage("    fill target: dungeon %u, expansion %u (%s)",
                plan.TargetDungeonId, uint32(plan.TargetExpansion),
                plan.TargetFromConfig ? "Bot.Dungeon.DungeonId" : "the resolved dungeon the most candidates can queue for");

        handler->PSendSysMessage("    still missing: %u tank, %u healer, %u damage (a 5-man needs %u/%u/%u minus the wait and the bots already queued for it)",
            plan.NeededTanks, plan.NeededHealers, plan.NeededDamage,
            uint32(lfg::LFG_TANKS_NEEDED), uint32(lfg::LFG_HEALERS_NEEDED), uint32(lfg::LFG_DPS_NEEDED));

        // The slots no candidate can cover are created instead of reported: the class is the pool's own class gap among the classes that
        // can declare the role *on the waiting player's faction*, the race is already
        // resolved for that faction (the finder queues the two teams separately), and
        // the level is the waiting human's.
        // The slots no candidate can cover that the *offline* pool can: the member is woken and the ordinary fill pass seats it, so no new
        // character is created for it.
        if (!plan.ToWake.empty())
        {
            std::string reuse;
            for (BotLfgFillPlan::Woken const& woken : plan.ToWake)
            {
                if (!reuse.empty())
                    reuse.append(", ");

                std::string const className = sChrClassesStore.LookupEntry(woken.Class)
                    ? sChrClassesStore.LookupEntry(woken.Class)->Name[sWorld->GetDefaultDbcLocale()]
                    : Trinity::StringFormat("class {}", uint32(woken.Class));

                reuse.append(Trinity::StringFormat("'{}' as {} (class {}, level {})", woken.Name,
                    lfg::GetRolesString(woken.Role), className, uint32(woken.Level)));
            }
            handler->PSendSysMessage("    to reuse: %s", reuse.c_str());
        }

        if (!plan.ToGenerate.empty())
        {
            std::string generate;
            for (BotLfgFillPlan::Generated const& generated : plan.ToGenerate)
            {
                if (!generate.empty())
                    generate.append(", ");

                std::string const className = generated.ClassName.empty()
                    ? Trinity::StringFormat("class {}", uint32(generated.Class)) : generated.ClassName;
                ChrRacesEntry const* raceEntry = sChrRacesStore.LookupEntry(generated.Race);
                std::string const raceName = raceEntry
                    ? raceEntry->Name[sWorld->GetDefaultDbcLocale()] : Trinity::StringFormat("race {}", uint32(generated.Race));

                generate.append(Trinity::StringFormat("{} as {} (class {}, {}, level {}, the pool holds {})", className,
                    lfg::GetRolesString(generated.Role), uint32(generated.Class), raceName, uint32(generated.Level), generated.Census));
            }
            handler->PSendSysMessage("    to generate: %s", generate.c_str());
        }

        // The cap is a note, never a block: the bot created above is held online for
        // this wait and the cap takes it back when the wait releases it. Saying so keeps a fleet that briefly reads above `Bot.AutoLogin.Max`
        // from looking like a broken cap.
        if (plan.GeneratingAboveCap)
            handler->PSendSysMessage("    note: the pool is at or above Bot.AutoLogin.Max; the bot(s) above are held online "
                "for this wait and the cap takes them back once it is served.");

        if (!plan.GenerateBlocked.empty())
            handler->PSendSysMessage("    generation blocked: %s", plan.GenerateBlocked.c_str());

        auto memberList = [](std::vector<BotLfgFillPlan::Member> const& members)
        {
            std::string text;
            for (BotLfgFillPlan::Member const& member : members)
            {
                if (!text.empty())
                    text.append(", ");
                text.append(Trinity::StringFormat("{} as {}", member.Name, lfg::GetRolesString(member.Role)));
                // The era match: a bot the target dungeon is out of era for is
                // moved into a timeline that covers it before its join, and put
                // back when it leaves the finder.
                if (member.EraRecordId)
                    text.append(Trinity::StringFormat(" (timeline {} first)", member.EraRecordId));
            }
            return text.empty() ? std::string("none") : text;
        };

        handler->PSendSysMessage("    queued for it by this manager: %s", memberList(plan.Queued).c_str());
        handler->PSendSysMessage("    would queue now: %s", memberList(plan.Chosen).c_str());
        if (!plan.Reason.empty())
            handler->PSendSysMessage("    why: %s", plan.Reason.c_str());
        for (std::string const& passed : plan.Passed)
            handler->PSendSysMessage("    passed: %s", passed.c_str());
    }

    bool HandleBotsDungeonCommand(ChatHandler* handler, Optional<std::string_view> what, Optional<std::string_view> name,
        Optional<std::string_view> value)
    {
        std::string_view subcommand = what ? *what : "status";
        if (StringEqualI(subcommand, "gathermax"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            Optional<uint32> const count = value ? Trinity::StringTo<uint32>(*value) : std::nullopt;
            if (!group || !count || !BotPullerOrders::SetGatherMax(group->GetGUID(), *count))
            {
                handler->SendSysMessage("Usage: .bots dungeon gathermax <character> <creatures, 0 for no bound>, for a member of a party with an instance run.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Gather bound of %s's run: %u creatures (0: none).", member->GetName().c_str(), *count);
            return true;
        }
        if (StringEqualI(subcommand, "carry"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            bool const on = value && StringEqualI(*value, "on");
            if (!group || !value || (!on && !StringEqualI(*value, "off")) || !BotPullerOrders::SetCarry(group->GetGUID(), on))
            {
                handler->SendSysMessage("Usage: .bots dungeon carry <character> <on|off>, for a member of a party with an instance run.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Carry of %s's run: %s.", member->GetName().c_str(), on ? "on" : "off");
            return true;
        }
        if (StringEqualI(subcommand, "route"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            if (!group || !value || !BotInstanceController::GiveRoute(group->GetGUID(), *value))
            {
                handler->SendSysMessage("Usage: .bots dungeon route <character> <route name | default | auto>, for a member of a party; the name is one of a dungeon guide's named_route lines.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Keystone route of %s's party: %s.", member->GetName().c_str(), std::string(*value).c_str());
            return true;
        }
        if (StringEqualI(subcommand, "count"))
        {
            // Cheap per-map instance counter (world thread, no bot state touched).
            std::map<uint32, std::pair<uint32, uint32>> perMap;
            std::map<uint32, uint32> populated;
            sMapMgr->DoForAllMaps([&](Map* map)
            {
                uint32 id = map->GetId();
                if (id != 2520 && id != 2521 && id != 1477 && id != 1458)
                    return;
                ++perMap[id].first;
                uint32 n = uint32(std::distance(map->GetPlayers().begin(), map->GetPlayers().end()));
                perMap[id].second += n;
                if (n)
                    ++populated[id];
            });
            for (uint32 id : { 2520u, 2521u, 1477u, 1458u })
                handler->PSendSysMessage("map %u: %u instances, %u players (%u populated)", id, perMap[id].first, perMap[id].second, populated[id]);
            return true;
        }
        if (!StringEqualI(subcommand, "status") && !StringEqualI(subcommand, "plan") && !StringEqualI(subcommand, "fill"))
        {
            handler->SendSysMessage("Usage: .bots dungeon [status | plan <name> | fill <name> | gathermax <character> <creatures> | carry <character> <on|off> | route <character> <name|default|auto>]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!StringEqualI(subcommand, "status") && !name)
        {
            handler->SendSysMessage("Usage: .bots dungeon [status | plan <name> | fill <name> | gathermax <character> <creatures> | carry <character> <on|off> | route <character> <name|default|auto>]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot dungeon queue: Bot.Dungeon.Enabled = %s, QueueWithoutPlayer = %s, DungeonId = %s%s, PartySize = %u%s.",
            sBotConfig->Dungeon.Enabled ? "1" : "0",
            sBotConfig->Dungeon.QueueWithoutPlayer ? "1" : "0",
            sBotConfig->Dungeon.DungeonId.c_str(),
            sBotConfig->Dungeon.DungeonId != "0" ? "" : " (0 = follow the waiting player's own queue)",
            uint32(sBotConfig->Dungeon.PartySize),
            sBotConfig->Dungeon.PartySize > 0 ? "" : " (0 = the dungeon's own size: 5, or 25 for a raid finder wing)");

        // A named plan/fill bypasses the fleet view: one player, one computation.
        if (name)
        {
            Player* target = ObjectAccessor::FindConnectedPlayerByName(std::string(*name));
            if (!target)
            {
                handler->PSendSysMessage("No player named '%s' is online.", std::string(*name).c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            BotLfgFillPlan const plan = StringEqualI(subcommand, "fill") ? sBotLfgMgr->FillPlayer(target) : sBotLfgMgr->PlanFill(target);
            handler->PSendSysMessage("Dungeon fill for '%s'%s (%s the fill):", plan.HumanName.c_str(),
                plan.HumanIsBot ? " - a bot, so this is a synthetic stand-in for a waiting real player" : "",
                plan.Applied ? "after applying" : "without applying");
            PrintFillPlan(handler, plan);
            return true;
        }

        std::vector<BotLfgStatus> const statuses = sBotLfgMgr->GetStatus();
        if (statuses.empty())
            handler->SendSysMessage("No bots are currently logged in.");
        else
        {
            uint32 queued = 0, roleChecks = 0, proposals = 0, inDungeon = 0, managed = 0;
            for (BotLfgStatus const& status : statuses)
            {
                switch (status.State)
                {
                    case uint8(lfg::LFG_STATE_QUEUED):            ++queued; break;
                    case uint8(lfg::LFG_STATE_ROLECHECK):         ++roleChecks; break;
                    case uint8(lfg::LFG_STATE_PROPOSAL):          ++proposals; break;
                    case uint8(lfg::LFG_STATE_DUNGEON):
                    case uint8(lfg::LFG_STATE_FINISHED_DUNGEON):  ++inDungeon; break;
                    default: break;
                }

                if (status.AssignedRole)
                    ++managed;
            }

            handler->PSendSysMessage("Bots: %u logged in, %u queued by this manager (queued %u, role check %u, proposal %u, in dungeon %u).",
                uint32(statuses.size()), managed, queued, roleChecks, proposals, inDungeon);
            handler->SendSysMessage("The last column is the bot's live Chromie Time record; \"back to N\" is the timeline a wait "
                "fill moved it off, which it returns to when it leaves the finder.");

            for (BotLfgStatus const& status : statuses)
            {
                std::string const roles = status.Roles ? lfg::GetRolesString(status.Roles) : std::string("-");
                std::string const assigned = status.AssignedRole ? lfg::GetRolesString(status.AssignedRole) : std::string("-");
                std::string const dungeon = status.DungeonId ? Trinity::StringFormat("{}", status.DungeonId) : std::string("-");
                std::string const proposal = status.ProposalId ? Trinity::StringFormat("{}", status.ProposalId) : std::string("-");
                std::string const queuedFor = status.AssignedDungeonId
                    ? Trinity::StringFormat("{} ({})", status.AssignedDungeonId, status.AssignedSelfQueue ? "self-queue" : "wait fill")
                    : std::string("-");

                std::string const era = status.EraRestoreRecordId
                    ? Trinity::StringFormat("{} (back to {})", status.EraRecordId, status.EraRestoreRecordId)
                    : Trinity::StringFormat("{}", status.EraRecordId);

                handler->PSendSysMessage("| %-14.14s | %-24.24s | %-16.16s | %-22.22s | %-7.7s | %-8.8s | %-7.7s | %s | %s |",
                    status.Name.c_str(), status.Guid.ToString().c_str(), BotLfgMgr::LfgStateName(status.State),
                    roles.c_str(), dungeon.c_str(), proposal.c_str(), assigned.c_str(), queuedFor.c_str(), era.c_str());
            }

            bool anyProposal = false;
            for (BotLfgStatus const& status : statuses)
                anyProposal = anyProposal || status.ProposalId != 0;

            if (!anyProposal)
                handler->SendSysMessage("No join proposal is waiting to be answered.");
        }

        // The runs themselves - one line per party this process
        // is driving through an instance (the bots above are in LFG_STATE_DUNGEON;
        // these are the ones its own map agrees about, i.e. the runs the
        // controller actually drives).
        std::vector<BotDungeonMgr::RunStatus> const runs = sBotDungeonMgr->GetRuns();
        handler->PSendSysMessage("Instance runs driven by Bot.Dungeon.Goal.Enabled = %s: %u (compiled dungeon guides keyed by instance map: %u).",
            sBotConfig->Dungeon.Goal.Enabled ? "1" : "0", uint32(runs.size()),
            sBotGuideMgr->GetDungeonGuideCount());

        for (BotDungeonMgr::RunStatus const& run : runs)
        {
            handler->PSendSysMessage("| %-24.24s | dungeon %-5u map %-6u | puller %-14.14s | %u member(s) | pack %-30.30s | %u pull(s), %u kill(s), %u death(s) |",
                run.Group.ToString().c_str(), run.DungeonId, run.MapId,
                run.Puller.empty() ? "-" : run.Puller.c_str(), run.Members,
                run.Pack.empty() ? "-" : run.Pack.c_str(), run.Pulls, run.Kills, run.Deaths);

            // The guide the run follows, the step
            // it is on, and what each member holding a role was last told.
            if (run.Guide.empty())
                handler->SendSysMessage("    guide: none compiled for this map - advancing by the proximity pack finder");
            else
                handler->PSendSysMessage("    guide: %s", run.Guide.c_str());

            if (!run.GuideStep.empty())
                handler->PSendSysMessage("    step : %s", run.GuideStep.c_str());

            for (std::string const& tip : run.Tips)
                handler->PSendSysMessage("    tip  : %s", tip.c_str());
        }

        // The human side: the half nothing else server-side reports. Recomputed
        // read-only on every call, so it says what the next sweep would do.
        std::vector<BotLfgFillPlan> const plans = sBotLfgMgr->GetHumanPlans();
        if (plans.empty())
        {
            handler->SendSysMessage("Waiting real players: none (no non-bot session is in LFG_STATE_QUEUED).");
            return true;
        }

        handler->PSendSysMessage("Waiting real players: %u (a sweep fills each with 1 tank + 1 healer + 3 damage minus what it covers).",
            uint32(plans.size()));
        for (BotLfgFillPlan const& plan : plans)
            PrintFillPlan(handler, plan);

        return true;
    }

    /// `.bots resume <name|all>`: delete the bot's `bot_stopped` row (every row
    /// with `all`). The pool logs the bot in again and it retries the same step with a fresh
    /// budget; a stopped bot a GM logged in by hand resumes its route in place.
    // `.bots self on|off [name]` - the bot AI drives the invoking player's own character (or the named
    // online player's, from the console) as a party member, or hands it back.
    /// The online player character a `.bots lfg` line names: a client's character (a self-bot's too), never a bot the
    /// framework drives - those queue through their own finder path.
    Player* FindLfgPlayer(ChatHandler* handler, std::string_view name)
    {
        std::string normalized(name);
        Player* player = normalizePlayerName(normalized) ? ObjectAccessor::FindConnectedPlayerByName(normalized) : nullptr;
        if (!player || !player->IsInWorld())
        {
            handler->PSendSysMessage("No online character named '%s'.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        if (sBotMgr->IsDrivenBot(player->GetGUID()))
        {
            handler->PSendSysMessage("'%s' is a bot: the finder queues bots through their own path (.bots dungeon).", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        return player;
    }

    bool HandleBotsLfgJoinCommand(ChatHandler* handler, std::string_view name, uint32 dungeonId, Optional<std::string_view> roleArg)
    {
        Player* player = FindLfgPlayer(handler, name);
        if (!player)
            return false;

        lfg::LFGDungeonData const* dungeon = sLFGMgr->GetLFGDungeonData(dungeonId);
        if (!dungeon)
        {
            handler->PSendSysMessage("No finder dungeon %u (an LFGDungeons id the finder loaded: a dungeon, a random entry or a raid finder wing).", dungeonId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!sLFGMgr->isOptionEnabled(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER | lfg::LFG_OPTION_ENABLE_RAID_BROWSER))
        {
            handler->SendSysMessage("The dungeon finder is disabled (DungeonFinder.OptionsMask).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        // The role named, else the role of the character's active specialization.
        uint8 role = lfg::PLAYER_ROLE_NONE;
        if (roleArg)
        {
            if (StringEqualI(*roleArg, "tank"))
                role = lfg::PLAYER_ROLE_TANK;
            else if (StringEqualI(*roleArg, "healer") || StringEqualI(*roleArg, "heal"))
                role = lfg::PLAYER_ROLE_HEALER;
            else if (StringEqualI(*roleArg, "damage") || StringEqualI(*roleArg, "dps"))
                role = lfg::PLAYER_ROLE_DAMAGE;
            else
            {
                handler->SendSysMessage("Usage: .bots lfg join <character> <dungeonId> [tank|healer|damage]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        else if (ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry())
            role = uint8(1 << (spec->Role + 1));

        // `LFGMgr::JoinLfg` drops a role no specialization of the class has and then returns without a join result.
        uint8 classRoles = lfg::PLAYER_ROLE_NONE;
        for (uint32 i = 0; i < MAX_SPECIALIZATIONS; ++i)
            if (ChrSpecializationEntry const* spec = sDB2Manager.GetChrSpecializationByIndex(player->GetClass(), i))
                classRoles |= uint8(1 << (spec->Role + 1));
        if (!(role & classRoles))
        {
            handler->PSendSysMessage("'%s' cannot queue as %s: no specialization of its class has that role.",
                player->GetName().c_str(), lfg::GetRolesString(role).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        // The client's own Find Group: a member who is not the leader of a premade group cannot queue it.
        Group* group = player->GetGroup();
        if (group && group->GetLeaderGUID() != player->GetGUID()
            && (group->GetMembersCount() >= MAX_GROUP_SIZE || !group->isLFGGroup()))
        {
            handler->PSendSysMessage("'%s' is in a group it does not lead: only the leader queues it.", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!group || group->GetLeaderGUID() == player->GetGUID())
            role |= lfg::PLAYER_ROLE_LEADER;

        lfg::LfgDungeonSet dungeons = { dungeonId };
        lfg::LfgJoinResultData result(lfg::LFG_JOIN_NO_LFG_OBJECT);
        sLFGMgr->JoinLfg(player, role, dungeons, &result);

        TC_LOG_INFO("lfg.join", "LFG join (.bots lfg join): {} ({}) dungeon {} '{}' roles {} -> {} ({}), state {}",
            player->GetName(), player->GetGUID().ToString(), dungeonId, dungeon->name, uint32(role),
            lfg::GetJoinResultName(result.result), uint32(result.result), uint32(sLFGMgr->GetState(player->GetGUID())));

        if (result.result == lfg::LFG_JOIN_OK)
        {
            handler->PSendSysMessage("LFG join ok: '%s' queued for %u '%s' as %s (%s).", player->GetName().c_str(), dungeonId,
                dungeon->name.c_str(), lfg::GetRolesString(role).c_str(),
                group ? "role check started for its group" : "queued alone");
            return true;
        }

        handler->PSendSysMessage("LFG join refused: '%s' for %u '%s' as %s: %s (%u).", player->GetName().c_str(), dungeonId,
            dungeon->name.c_str(), lfg::GetRolesString(role).c_str(), lfg::GetJoinResultName(result.result), uint32(result.result));
        for (std::string_view missing : result.playersMissingRequirement)
            handler->PSendSysMessage("  %s does not meet the requirements.", std::string(missing).c_str());
        for (auto const& [memberGuid, locks] : result.lockmap)
        {
            std::string memberName;
            if (!sCharacterCache->GetCharacterNameByGuid(memberGuid, memberName))
                memberName = memberGuid.ToString();
            for (auto const& [entry, lock] : locks)
            {
                uint32 const lockedId = entry & 0x00FFFFFF;
                if (lockedId != dungeonId)
                    continue;
                handler->PSendSysMessage("  %s: %u locked by %s (%u), required item level %u, current %.1f.", memberName.c_str(),
                    lockedId, lfg::GetLockStatusName(lock.lockStatus), lock.lockStatus, uint32(lock.requiredItemLevel), lock.currentItemLevel);
            }
        }
        handler->SetSentErrorMessage(true);
        return false;
    }

    bool HandleBotsLfgLeaveCommand(ChatHandler* handler, std::string_view name)
    {
        Player* player = FindLfgPlayer(handler, name);
        if (!player)
            return false;

        ObjectGuid const guid = player->GetGUID();
        Group* group = player->GetGroup();
        ObjectGuid const queued = group ? group->GetGUID() : guid;
        lfg::LfgState const state = sLFGMgr->GetState(queued);
        if (state != lfg::LFG_STATE_QUEUED && state != lfg::LFG_STATE_ROLECHECK && state != lfg::LFG_STATE_PROPOSAL)
        {
            handler->PSendSysMessage("'%s' is not in the finder queue (state %s).", player->GetName().c_str(), lfg::GetStateString(state).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (group && group->GetLeaderGUID() != guid)
        {
            handler->PSendSysMessage("'%s' does not lead its group: only the leader takes it out of the queue.", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        sLFGMgr->LeaveLfg(queued);
        TC_LOG_INFO("lfg.leave", "LFG leave (.bots lfg leave): {} ({}) from state {}, now {}", player->GetName(), guid.ToString(),
            uint32(state), uint32(sLFGMgr->GetState(queued)));
        handler->PSendSysMessage("LFG leave: '%s' left the finder (was %s).", player->GetName().c_str(), lfg::GetStateString(state).c_str());
        return true;
    }
}
