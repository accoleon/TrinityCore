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
// Bot commands: quests, guide steps, goals and the quest defect lists.

#include "GameTables.h"
#include "BotRoutePhase.h"
#include "BotStrikeOrder.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotInstanceController.h"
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
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotOutputModel.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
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
    /// `.bots sim turnin <botname> <questId>` - stage a quest turn-in through the real bot path.
    bool HandleBotsSimTurnInCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string outcome;
        bool const ok = sBotQuestMgr->SimTurnIn(bot, questId, outcome);
        handler->PSendSysMessage("Bot '%s' turn-in of quest %u: %s", bot->GetName().c_str(), questId, outcome.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    // Questing bots that are not making progress (`.bots stuck [all]`).
    // .bots guide cond <stepId> [botName]
    // Each role's rows of one compiled guide step evaluated against a bot (the named one, else the
    // selected player): kind/args, value (true/false/unknown) and the role result.
    bool HandleBotsGuideCondCommand(ChatHandler* handler, uint32 stepId, Optional<std::string_view> botName)
    {
        Player* bot = botName ? ObjectAccessor::FindConnectedPlayerByName(std::string(*botName)) : handler->getSelectedPlayer();
        if (!bot)
        {
            handler->SendSysMessage("No such bot online (name one, or select it).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        BotGuideStep const* step = sBotGuideMgr->FindStepById(stepId, bot);
        if (!step)
        {
            handler->PSendSysMessage("No guide step %u.", stepId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Step %u (quest %u, %zu condition rows%s) for bot '%s':", stepId, step->QuestId,
            step->Conditions.size(), step->Bound ? ", bound" : "", bot->GetName().c_str());
        struct RoleInfo { BotGuideStepCondition::Role Role; char const* Name; bool Unknown; };
        for (RoleInfo const& ri : { RoleInfo{ BotGuideStepCondition::Role::Only, "only", true },
            RoleInfo{ BotGuideStepCondition::Role::Future, "future", true },
            RoleInfo{ BotGuideStepCondition::Role::Complete,
                step->Bound ? "complete (bound row: the controller's done rule)" : "complete (unbound row: OR with the action's done rule)", false } })
        {
            std::string trace, failing;
            bool any = false;
            for (BotGuideStepCondition const& c : step->Conditions)
                any = any || c.StepRole == ri.Role;
            if (!any)
                continue;
            bool const ok = (ri.Role == BotGuideStepCondition::Role::Complete && step->Bound)
                ? EvaluateBotGuideBoundDone(bot, *step, &trace, &failing)
                : EvaluateBotGuideRole(bot, *step, ri.Role, ri.Unknown, false, &trace, &failing);
            handler->PSendSysMessage("%s: %s", ri.Name, ok ? "PASS" : "FAIL");
            handler->SendSysMessage(trace);
        }
        return true;
    }

    // .bots guide condstats : the per-kind true/false/unknown totals of the |only/|future evaluator
    bool HandleBotsGuideCondStatsCommand(ChatHandler* handler)
    {
        handler->PSendSysMessage("Guide conditions (kind=true/false/unknown): %s", BotGuideCondCounterSummary().c_str());
        return true;
    }

    bool HandleBotsCoverageCommand(ChatHandler* handler)
    {
        BotPoolCoverage const coverage = sBotPoolMgr->GetCoverage();
        handler->PSendSysMessage("Bot pool covers %u/%u Alliance race/class combination(s).", coverage.Covered, coverage.Total);
        for (std::pair<uint8, uint8> const& pair : coverage.Missing)
            handler->PSendSysMessage("Missing: race %u class %u", uint32(pair.first), uint32(pair.second));
        return true;
    }

    bool HandleBotsGoalCommand(ChatHandler* handler, std::string_view botName, std::string_view goalName)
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

    Player* FindStagedBot(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
        }
        return bot;
    }

    // .bots prey <bot> status|table|accept <quest>|use|complete - a Prey hunt's steps through PreyHuntMgr: the bot opens the
    // Hunt Table beside it, accepts a target from it, uses its nearest hunt object in reach (a click, or an attack on a
    // hostile one) and turns the hunt in from the quest log. `status` prints the hunt, the bot's own objects and its open portal.
    bool HandleBotsPreyCommand(ChatHandler* handler, std::string_view botName, std::string_view action, Optional<uint32> questId)
    {
        static constexpr std::array<char const*, 9> ObjectNames =
        {
            "CoalescingAnguish", "CoalescedAnguish", "Trap", "Remnant", "Ambusher", "AmbushTrail", "WoundedPrey", "Crystal", "Target"
        };
        static constexpr uint32 NPC_HUNT_TABLE = 245824;

        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;

        auto fail = [&](std::string const& message)
        {
            handler->SendSysMessage(message);
            handler->SetSentErrorMessage(true);
            return false;
        };

        if (action == "status")
        {
            if (GameObject const* portal = sPreyHuntMgr->GetPortal(bot))
                handler->SendSysMessage(Trinity::StringFormat("portal {:.1f} {:.1f} {:.1f} dist {:.1f} {}", portal->GetPositionX(), portal->GetPositionY(), portal->GetPositionZ(),
                    bot->GetExactDist(portal), portal->GetGUID().ToString()));
            Optional<Prey::HuntStatus> const status = sPreyHuntMgr->GetHuntStatus(bot);
            if (!status)
            {
                handler->SendSysMessage(Trinity::StringFormat("prey {}: no hunt, at table {}", bot->GetName(), sPreyHuntMgr->IsAtHuntTable(bot) ? 1 : 0));
                return true;
            }
            handler->SendSysMessage(Trinity::StringFormat("prey {}: quest {} stage {} progress {}/{} in zone {} ambushed {} combat {} alive {} hp {:.0f} crystal {:.1f} {:.1f} {:.1f}",
                bot->GetName(), status->Target->QuestId, uint32(status->Stage), status->Progress, status->MaxProgress, sPreyHuntMgr->IsInHuntZone(bot) ? 1 : 0,
                sPreyHuntMgr->IsAmbushed(bot) ? 1 : 0, bot->IsInCombat() ? 1 : 0, bot->IsAlive() ? 1 : 0, bot->GetHealthPct(),
                status->Target->Crystal.GetPositionX(), status->Target->Crystal.GetPositionY(), status->Target->Crystal.GetPositionZ()));
            for (Prey::HuntObject const& object : sPreyHuntMgr->GetHuntObjects(bot))
                handler->SendSysMessage(Trinity::StringFormat("object {} {:.1f} {:.1f} {:.1f} dist {:.1f} {}", ObjectNames[size_t(object.Type)], object.Pos.GetPositionX(),
                    object.Pos.GetPositionY(), object.Pos.GetPositionZ(), bot->GetExactDist(object.Pos), object.Guid.ToString()));
            return true;
        }

        if (action == "table")
        {
            Creature* table = bot->FindNearestCreature(NPC_HUNT_TABLE, 10.0f);
            if (!table || !table->AI()->OnGossipHello(bot) || !sPreyHuntMgr->IsAtHuntTable(bot))
                return fail(Trinity::StringFormat("prey {}: no Hunt Table in reach", bot->GetName()));
            handler->SendSysMessage(Trinity::StringFormat("prey {}: at the Hunt Table", bot->GetName()));
            return true;
        }

        if (action == "accept" && questId)
        {
            bool const accepted = sPreyHuntMgr->AcceptHunt(bot, *questId);
            TC_LOG_INFO("server.prey", "Prey hunt: {} asks for quest {} at table {}: {}", bot->GetName(), *questId, sPreyHuntMgr->IsAtHuntTable(bot) ? 1 : 0, accepted ? "accepted" : "refused");
            handler->SendSysMessage(Trinity::StringFormat("prey {}: quest {} {}", bot->GetName(), *questId, accepted ? "accepted" : "refused"));
            return true;
        }

        if (action == "complete")
        {
            bool const completed = sPreyHuntMgr->CompleteHunt(bot);
            handler->SendSysMessage(Trinity::StringFormat("prey {}: {}", bot->GetName(), completed ? "turned in" : "nothing to turn in"));
            return true;
        }

        if (action == "use")
        {
            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
            std::vector<Prey::HuntObject> objects = sPreyHuntMgr->GetHuntObjects(bot);
            std::ranges::sort(objects, {}, [bot](Prey::HuntObject const& object) { return bot->GetExactDist(object.Pos); });
            for (Prey::HuntObject const& object : objects)
            {
                if (object.Type == Prey::ObjectType::AmbushTrail)
                    continue;

                if (object.Type == Prey::ObjectType::Remnant)
                {
                    GameObject* go = ObjectAccessor::GetGameObject(*bot, object.Guid);
                    if (!go || !go->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
                        continue;
                    go->Use(bot);
                }
                else
                {
                    Creature* creature = ObjectAccessor::GetCreature(*bot, object.Guid);
                    if (!creature)
                        continue;
                    if (creature->IsHostileTo(bot))
                        bot->Attack(creature, true);
                    else if (creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && creature->IsWithinDistInMap(bot, creature->GetCombatReach() + 4.0f))
                        creature->HandleSpellClick(bot);
                    else
                        continue;
                }
                handler->SendSysMessage(Trinity::StringFormat("prey {}: used {}", bot->GetName(), ObjectNames[size_t(object.Type)]));
                return true;
            }
            return fail(Trinity::StringFormat("prey {}: no hunt object in reach", bot->GetName()));
        }

        return fail("Usage: .bots prey <bot> status|table|accept <quest>|use|complete");
    }

    Quest const* FindStagedQuest(ChatHandler* handler, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            handler->SendSysMessage(Trinity::StringFormat("Quest {} does not exist.", questId));
            handler->SetSentErrorMessage(true);
        }
        return quest;
    }

    void ReportQuestStatus(ChatHandler* handler, Player* bot, uint32 questId, std::string_view verb)
    {
        QuestStatus const st = bot->GetQuestStatus(questId);
        BotEvent("Guide", "quest", "staged").Bot(bot).By("gm").UInt("quest", questId).Str("verb", verb).UInt("status", uint32(st)).Emit();
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {} {}: status {} ({})", bot->GetName(), questId, verb,
            uint32(st), st == QUEST_STATUS_NONE ? "none" : st == QUEST_STATUS_COMPLETE ? "complete"
                : st == QUEST_STATUS_INCOMPLETE ? "incomplete" : st == QUEST_STATUS_REWARDED ? "rewarded" : "failed"));
    }

    /// `.bots quest <bot> add <questId>`: `.quest add` on the bot (CanAddQuest + AddQuestAndCheckCompletion).
    /// A non-repeatable quest the bot has already turned in has its rewarded flag cleared first (also when the
    /// quest is already active, which repairs a bot left with both): a real character never holds a quest in
    /// the log and rewarded at once, and the guide engine reads the rewarded flag as "done".
    bool HandleBotsQuestAddCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        bool cleared = false;
        if (!quest->IsRepeatable() && bot->IsQuestRewarded(questId))
        {
            bot->RemoveRewardedQuest(questId);
            cleared = true;
        }
        if (!bot->IsActiveQuest(questId) && bot->CanAddQuest(quest, true))
            bot->AddQuestAndCheckCompletion(quest, nullptr);
        ReportQuestStatus(handler, bot, questId, "add");
        if (cleared)
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {}: rewarded flag cleared.", bot->GetName(), questId));
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.quest complete`'s objective sequence: every objective's progress to its amount.
    void CompleteStagedObjectives(Player* bot, Quest const* quest)
    {
        for (QuestObjective const& obj : quest->Objectives)
        {
            if (obj.Type == QUEST_OBJECTIVE_ITEM)
            {
                uint32 const have = bot->GetItemCount(obj.ObjectID, true);
                if (have < uint32(obj.Amount))
                {
                    ItemPosCountVec dest;
                    if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj.ObjectID, obj.Amount - have) == EQUIP_ERR_OK)
                        if (Item* item = bot->StoreNewItem(dest, obj.ObjectID, true))
                            bot->SendNewItem(item, obj.Amount - have, true, false);
                }
            }
            else if (obj.Type == QUEST_OBJECTIVE_MONEY)
                bot->ModifyMoney(obj.Amount);
            else if (obj.Type != QUEST_OBJECTIVE_PROGRESS_BAR && obj.Type != QUEST_OBJECTIVE_CURRENCY
                && obj.Type != QUEST_OBJECTIVE_MIN_REPUTATION && obj.Type != QUEST_OBJECTIVE_MAX_REPUTATION)
                bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj.Type), obj.ObjectID, obj.Amount);
        }
        bot->CompleteQuest(quest->GetQuestId());
    }

    /// `.bots quest <bot> complete <questId>`: `.quest complete` on the bot.
    bool HandleBotsQuestCompleteCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' does not have quest {}.", botName, questId));
            handler->SetSentErrorMessage(true);
            return false;
        }
        CompleteStagedObjectives(bot, quest);
        ReportQuestStatus(handler, bot, questId, "complete");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.bots quest <bot> reward <questId>`: the quest is added when the bot does not have it (no
    /// prerequisite check: this marks a chain's earlier links done), completed like `.quest
    /// complete`, then `.quest reward`'s RewardQuest with no reward item.
    bool HandleBotsQuestRewardCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_REWARDED)
        {
            if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
                bot->AddQuest(quest, nullptr);
            if (bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
                CompleteStagedObjectives(bot, quest);
            if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
                bot->RewardQuest(quest, LootItemType::Item, 0, bot, false);
        }
        ReportQuestStatus(handler, bot, questId, "reward");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.bots quest <bot> remove <questId>`: `.quest remove` on the bot, the rewarded flag included.
    bool HandleBotsQuestRemoveCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        QuestStatus const oldStatus = bot->GetQuestStatus(questId);
        if (oldStatus != QUEST_STATUS_NONE)
        {
            bot->RemoveActiveQuest(questId, false);
            if (oldStatus != QUEST_STATUS_REWARDED)
            {
                bot->TakeQuestSourceItem(questId, false);
                if (quest->HasFlag(QUEST_FLAGS_FLAGS_PVP))
                {
                    bot->pvpInfo.IsHostile = bot->pvpInfo.IsInHostileArea || bot->HasPvPForcingQuest();
                    bot->UpdatePvPState();
                }
            }
            bot->RemoveRewardedQuest(questId);
            bot->DespawnPersonalSummonsForQuest(questId);
            sScriptMgr->OnQuestStatusChange(bot, questId);
            sScriptMgr->OnQuestStatusChange(bot, quest, oldStatus, QUEST_STATUS_NONE);
        }
        ReportQuestStatus(handler, bot, questId, "remove");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    bool HandleBotsQuestCommand(ChatHandler* handler, std::string_view botName, std::string_view verb, uint32 questId, Optional<uint32> count)
    {
        if (verb == "add")
            return HandleBotsQuestAddCommand(handler, botName, questId);
        if (verb == "complete")
            return HandleBotsQuestCompleteCommand(handler, botName, questId);
        if (verb == "reward")
            return HandleBotsQuestRewardCommand(handler, botName, questId);
        if (verb == "remove")
            return HandleBotsQuestRemoveCommand(handler, botName, questId);
        // `.quest objective complete <id>` on the bot, for an ITEM or counted objective (the id is the
        // quest_objectives ID; the number after the verb is that id, not a quest id). With a count the
        // objective is set to that progress (capped at its amount), else it is filled.
        if (verb == "objective")
        {
            Player* bot = FindStagedBot(handler, botName);
            if (!bot)
                return false;
            QuestObjective const* obj = sObjectMgr->GetQuestObjective(questId);
            if (!obj)
            {
                handler->SendSysMessage("No such quest objective.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            uint32 const wanted = count ? std::min<uint32>(*count, uint32(std::max<int32>(obj->Amount, 0))) : uint32(std::max<int32>(obj->Amount, 0));
            if (obj->Type == QUEST_OBJECTIVE_ITEM)
            {
                uint32 const have = bot->GetItemCount(obj->ObjectID, true);
                ItemPosCountVec dest;
                if (have < wanted
                    && bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj->ObjectID, wanted - have) == EQUIP_ERR_OK)
                    if (Item* item = bot->StoreNewItem(dest, obj->ObjectID, true))
                        bot->SendNewItem(item, wanted - have, true, false);
            }
            else if (!count)
                bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj->Type), obj->ObjectID, obj->Amount);
            else
            {
                // Partial progress: the credit path for the missing part, a direct set to lower it.
                int32 const have = bot->GetQuestObjectiveData(*obj);
                if (int32(wanted) > have)
                    bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj->Type), obj->ObjectID, int64(int32(wanted) - have));
                else if (int32(wanted) < have)
                    bot->SetQuestObjectiveData(*obj, int32(wanted));
            }
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' objective {} (quest {}): data {}/{}", bot->GetName(), questId,
                obj->QuestID, bot->GetQuestObjectiveData(*obj), obj->Amount));
            return true;
        }
        if (verb == "credit")
        {
            Player* bot = FindStagedBot(handler, botName);
            if (!bot)
                return false;
            std::string const text = BotQuestMgr::DescribeObjectiveCredit(bot, questId);
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {}: {}", bot->GetName(), questId,
                text.empty() ? "no open MONSTER objective" : text));
            return true;
        }
        handler->SendSysMessage("Usage: .bots quest <bot> add|complete|reward|remove|credit <questId> | objective <questObjectiveId> [count]");
        handler->SetSentErrorMessage(true);
        return false;
    }

    /// `.bots guide stage <bot> <step_order> [guideKey]`: put an online bot on a guide step - goal questing,
    /// its in-memory route state, then its cursor through the bot's own save path. The goal is set in the same
    /// call, so the bot selects no guide of its own before the step is staged.
    bool HandleBotsGuideStageCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;
        std::string error, usedKey;
        if (sBotMgr->GetBotGoal(bot) != BotGoal::Questing && !sBotMgr->SetBotGoalByName(std::string(botName), BotGoal::Questing, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint32 index = 0;
        // A bot in the stopped set runs no step (UpdateBot returns on IsStepStopped): the stage clears the stop first
        // (`.bots resume`'s path), then stages, so ResumeStopped's state reset never undoes the staged step.
        bool const clearedStop = sBotQuestMgr->IsStepStopped(bot->GetGUID()) && sBotQuestMgr->ResumeStopped(bot->GetGUID(), "gm_stage") != 0;
        if (!sBotQuestMgr->StageAtStep(bot, std::string(key), stepOrder, error, index, usedKey, clearedStop))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' not staged: {}", botName, error));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' staged at guide '{}' step_order {} (index {}){}", botName, usedKey, stepOrder, index,
            clearedStop ? " (cleared stop)" : ""));
        return true;
    }

    /// `.bots guide floor <bot> <step_order> <guide key>` - the z (and the floor rule) each row of the guide's
    /// step resolves to for the bot where it is now (from the ground, or projected from the air), as the controller does.
    bool HandleBotsGuideFloorCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(std::string(key));
        if (!route)
        {
            handler->SendSysMessage(Trinity::StringFormat("No guide '{}'.", std::string(key)));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' at ({:.1f}, {:.1f}, {:.1f}) map {} flying {} in_air {}:", botName, bot->GetPositionX(),
            bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(), uint32(bot->IsFlying()), uint32(BotTravelMgr::InAir(bot))));
        for (size_t i = 0; i < route->Steps.size(); ++i)
        {
            BotGuideStep const& row = route->Steps[i];
            if (row.Order != stepOrder || !row.HasCoordinate())
                continue;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            char const* rule = "none";
            bool const ok = sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z, &rule);
            handler->SendSysMessage(Trinity::StringFormat("  index {} step_id {} action {} force_walk {}: {} ({:.2f}, {:.2f}, {:.2f}) rule {}", i, row.StepId,
                uint32(row.Action), uint32(row.ForceWalk), ok ? "resolved" : "unresolved", x, y, z, rule));
        }
        return true;
    }

    /// `.bots problems [open|fixed] [<limit>]` — list the quest-defect ledger
    /// (the work list of quests the server cannot run for a bot).
    /// `.bots problems fix <questId> <reason>` — mark one defect as fixed (a
    /// shipped fix removed it; the row stays as history).
    /// `.bots problems decide <questId> <reason> <decision>` — record what an
    /// operator concluded about an open defect (BotMgr's vocabulary), which is
    /// independent of `fixed`.
    bool HandleBotsProblemsCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> reason, Optional<std::string_view> decision)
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

        if (what && StringEqualI(*what, "decide"))
        {
            if (!number || !reason || !decision)
            {
                handler->SendSysMessage("Usage: .bots problems decide <questId> <reason> <decision>");
                handler->PSendSysMessage("Decisions: %s.", BotMgr::GetProblemDecisionNames().c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotMgr->SetQuestProblemDecision(*number, std::string(*reason), *decision, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Quest defect (quest %u, reason '%s') is now '%.*s' (fixed is unchanged).",
                *number, std::string(*reason).c_str(), int(decision->size()), decision->data());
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
                    handler->SendSysMessage("Usage: .bots problems [open|fixed] [<limit>] | .bots problems fix <questId> <reason> | .bots problems decide <questId> <reason> <decision>");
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

            // The durable closure proof, when the row carries one: short, because the
            // column is a verdict and the full text is a query away (it is the reason
            // this column exists - `detail` cannot hold it).
            if (!problem.Proof.empty())
            {
                std::string const proof = problem.Proof.size() > 60
                    ? problem.Proof.substr(0, 57) + "..." : problem.Proof;
                detail += " | PROOF: " + proof;
            }

            handler->PSendSysMessage("| %-8u | %-20.20s | %-13.13s | %2u | %2u | %5u | %s | %s",
                problem.QuestId, problem.Reason.c_str(), problem.Decision.c_str(), uint32(problem.Race),
                uint32(problem.BotClass), problem.Occurrences, problem.LastSeen.c_str(), detail.c_str());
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

        // What an operator has concluded about the rows that were read: an
        // `undecided` count is the honest size of the untriaged backlog.
        std::map<std::string, uint32> byDecision;
        for (BotQuestProblem const& problem : problems)
            ++byDecision[problem.Decision];

        std::string decisions;
        for (auto const& entry : byDecision)
            decisions += Trinity::StringFormat("{}{} {}", decisions.empty() ? "" : "; ", entry.first, entry.second);

        handler->PSendSysMessage("By decision: %s", decisions.c_str());
        return true;
    }

    // .bots chromietime <botname> [<era|record id>|off]
    // Chromie Time (Timewalking Campaigns) of a bot: online it is applied live, parked it is
    // written for the next login (the same online/parked split as `.bots teleport`).
    bool HandleBotsChromieTimeCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> timeline)
    {
        if (!timeline)
        {
            int32 expansionId = 0;
            std::string error;
            if (!sBotMgr->GetBotChromieTime(std::string(botName), expansionId, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            if (UIChromieTimeExpansionInfoEntry const* entry = (expansionId > 0) ? sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(expansionId)) : nullptr)
                handler->PSendSysMessage("Bot '%s' is in Chromie Time %d - %s (expansion mask 0x%X, content tuning %d).",
                    botName.data(), expansionId, Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)), uint32(entry->ExpansionMask), entry->ContentTuningID);
            else
                handler->PSendSysMessage("Bot '%s' is not in Chromie Time.", botName.data());

            return true;
        }

        int32 expansionId = 0;
        if (*timeline != "off")
        {
            Optional<uint32> resolved = Player::ResolveChromieTimeExpansion(*timeline);
            if (!resolved)
            {
                handler->PSendSysMessage("Unknown Chromie Time timeline '%s': use a timeline record id, an era keyword this client's records actually carry (`.chromietime list` prints each record's era and mask), or `off`.",
                    std::string(*timeline).c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            expansionId = int32(*resolved);
        }

        std::string error;
        if (!sBotMgr->SetBotChromieTime(std::string(botName), expansionId, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (UIChromieTimeExpansionInfoEntry const* entry = (expansionId > 0) ? sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(expansionId)) : nullptr)
            handler->PSendSysMessage("Bot '%s' is now in Chromie Time %d - %s.", botName.data(), expansionId,
                Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)));
        else
            handler->PSendSysMessage("Bot '%s' left Chromie Time.", botName.data());

        return true;
    }
}
