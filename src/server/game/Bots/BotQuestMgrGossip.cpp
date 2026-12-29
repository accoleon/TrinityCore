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
// BotQuestMgr: objectives credited by talking to a creature, gossip menus and Chromie Time.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "BotAggroMap.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "ConditionMgr.h"
#include "ConversationDataStore.h"
#include "CriteriaHandler.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "GameObject.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "NPCPackets.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Vehicle.h"
#include "QuestDef.h"
#include "PreyHuntMgr.h"
#include "QuestPackets.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Util.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldQuestMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrActionsShared.h"

using namespace BotQuestDetail;

namespace
{
    // Gossip credit interaction (CreditGossipObjective). The NPC is one near the
    // objective step's own guide point whose SmartAI credits an open objective: a
    // priced gossip option of another kind (towns have a few: pet healers, talent
    // masters, the Darkmoon Faire) is not this quest's interaction, and a free
    // option counts only when the NPC's own script answers that very option with
    // the objective's credit.
    constexpr float BOT_PAID_GOSSIP_RANGE = 60.0f;
    // A bound talk row's gossip pick that credited nothing at once is not repeated for this long - the NPC's
    // answer to it is still on its way (the Death Knight Initiate 28406 turns hostile and attacks 5 s after the duel pick).
    constexpr uint32 BOT_STEP_GOSSIP_ANSWER_MS = 7000;
    constexpr uint32 BOT_OBJECTIVE_GOSSIP_MAX_TRIES = 4;
    // How far from the bot the row's objective creatures are looked for (the row's own walk brings it to their point).
    constexpr float BOT_OBJECTIVE_GOSSIP_RANGE = 80.0f;
    char const* const STOP_CHROMIE_TIME_CHOICE = "chromie_time_choice_failed";

    /// The first incomplete TALKTO objective of \a questId, as the creature entry
    /// the bot has to talk to (\a npcEntry, from the objective's ObjectID). Zygor
    /// guides walk to these NPCs on a `talk` step (`talk with Wrathion |q
    /// 66577/1`), which is where the credit belongs; false when the quest has no
    /// such objective left.
    bool FindIncompleteTalkToObjective(Player* bot, uint32 questId, uint32& npcEntry, BotGuideStep const* row = nullptr)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        uint32 const stepNpc = row ? row->NpcId : 0;
        // A step that names a creature one of the quest's TALKTO objectives names talks to that creature only.
        bool const stepNpcNamed = stepNpc && std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_TALKTO && objective.ObjectID == int32(stepNpc);
        });
        // The row's NPC gives the row's own open objective another way (a gossip option's kill credit): the quest's TALKTO
        // creature belongs to another row and may stand far off.
        if (stepNpc && !stepNpcNamed && row->QuestId == questId && row->ObjectiveIndex >= 1)
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, row->ObjectiveIndex);
                own && own->Type != QUEST_OBJECTIVE_TALKTO && !IsGuideQuestObjectiveDone(bot, questId, *own))
                return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_TALKTO)
                continue;
            if (stepNpcNamed && objective.ObjectID != int32(stepNpc))
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            // Sequenced behind an open objective: the talk would credit nothing yet.
            if (objective.ObjectID <= 0 || !bot->IsQuestObjectiveCompletable(questId, objective.ID))
                continue;

            npcEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }

    /// True when \a creature's gossip menu - the one this *bot* would be shown,
    /// conditions included - has an option that costs money. A priced option is the
    /// shape of a "pay for the interaction" objective; only 22 exist in this
    /// dataset's whole `gossip_menu_option`.
    bool CreatureHasPricedGossipOption(Player* bot, Creature* creature)
    {
        uint32 const menuId = bot->GetGossipMenuForSource(creature);
        if (!menuId)
            return false;

        for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
            if (item.BoxMoney > 0 && item.Conditions.Meets(bot, creature))
                return true;

        return false;
    }

    /// Whether the server opens \a creature's gossip to \a bot (Player::GetNPCIfCanInteractWith's reaction and combat rules): a
    /// neutral creature talks although the bot could attack it.
    bool TalksTo(Player const* bot, Creature const* creature)
    {
        if (!creature->IsInteractionAllowedWhileHostile() && creature->GetReactionTo(bot) <= REP_UNFRIENDLY)
            return false;
        return !creature->IsInCombat() || creature->IsInteractionAllowedInCombat();
    }

    /// Whether \a creature has to be fought and not talked to or clicked.
    bool IsForFighting(Player const* bot, Creature const* creature)
    {
        return bot->IsValidAttackTarget(creature) && !TalksTo(bot, creature);
    }

    /// Whether \a creature may be asked for a free gossip pick: a friendly, calm NPC in the bot's phase.
    bool IsFreeGossipSource(Player* bot, Creature* creature)
    {
        return bot->InSamePhase(creature) && !creature->IsInCombat() && !bot->IsValidAttackTarget(creature);
    }

    /// Whether \a creature's SmartAI answers a pick of option \a orderIndex in menu \a menuId with the kill credit of
    /// one of \a entries (SMART_ACTION_CALL_KILLEDMONSTER on the gossip-select row or along its link chain), for the
    /// script keyed by the creature's spawn when it has one, else by its entry.
    /// With \a talk the answer looked for is the talk credit of the creature itself.
    bool SmartGossipSelectCredits(Player* bot, Creature* creature, uint32 menuId, uint32 orderIndex,
        std::vector<uint32> const& entries, bool talk = false)
    {
        if (creature->GetAIName() != "SmartAI")
            return false;

        SmartAIEventList events;
        if (creature->GetSpawnId())
            events = sSmartScriptMgr->GetScript(-int32(creature->GetSpawnId()), SMART_SCRIPT_TYPE_CREATURE);
        if (events.empty())
            events = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);

        auto const credits = [&entries, talk](SmartScriptHolder const& holder)
        {
            if (talk)
                return holder.action.type == SMART_ACTION_CREDIT_QUEST_OBJECTIVE_TALK_TO;
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER
                && std::find(entries.begin(), entries.end(), holder.action.killedMonster.creature) != entries.end();
        };

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_SELECT || holder.event.gossip.sender != menuId
                || holder.event.gossip.action != orderIndex
                || !sConditionMgr->IsObjectMeetingSmartEventConditions(holder.entryOrGuid, holder.event_id,
                    holder.source_type, bot, creature))
                continue;

            if (credits(holder))
                return true;

            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }

        return false;
    }

    /// True when the menu \a bot would be shown by \a creature, conditions included, has a free option the
    /// creature's script answers with the credit of one of \a entries.
    bool CreatureHasFreeCreditOption(Player* bot, Creature* creature, std::vector<uint32> const& entries)
    {
        if (entries.empty() || !IsFreeGossipSource(bot, creature))
            return false;

        uint32 const menuId = bot->GetGossipMenuForSource(creature);
        if (!menuId)
            return false;

        for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
            if (!item.BoxMoney && item.Conditions.Meets(bot, creature)
                && SmartGossipSelectCredits(bot, creature, menuId, item.OrderIndex, entries))
                return true;

        return false;
    }

    /// The NPC a gossip-credited objective belongs to: the creature nearest the bot that has a priced gossip option and
    /// whose SmartAI credits one of \a entries, else the nearest one with a free option that credits one of
    /// \a freeEntries. It stands within BOT_PAID_GOSSIP_RANGE (2d) of the step's point \a x, \a y; the bot stands
    /// within that range of the point too, so the search around the bot is twice as wide. The option itself is re-read
    /// from the menu the bot is actually offered before it is selected. nullptr when none.
    Creature* FindCreditGossipNpc(Player* bot, std::vector<uint32> const& entries,
        std::vector<uint32> const& freeEntries, float x, float y)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * BOT_PAID_GOSSIP_RANGE, FindCreatureOptions());

        auto const& index = GetSaiCreditIndex();
        auto const creditsEntry = [&](Creature const* creature)
        {
            for (uint32 const entry : entries)
                if (auto const itr = index.find(entry); itr != index.end())
                    for (auto const& [sourceType, entryOrGuid] : itr->second)
                        if (sourceType == SMART_SCRIPT_TYPE_CREATURE
                            && (entryOrGuid == int32(creature->GetEntry()) || entryOrGuid == -int32(creature->GetSpawnId())))
                            return true;
            return false;
        };

        Creature* priced = nullptr;
        Creature* free = nullptr;
        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive() || !creature->IsGossip() || creature->GetExactDist2d(x, y) > BOT_PAID_GOSSIP_RANGE)
                continue;

            if (creditsEntry(creature) && CreatureHasPricedGossipOption(bot, creature))
            {
                if (!priced || bot->GetDistance(creature) < bot->GetDistance(priced))
                    priced = creature;
            }
            else if (CreatureHasFreeCreditOption(bot, creature, freeEntries))
            {
                if (!free || bot->GetDistance(creature) < bot->GetDistance(free))
                    free = creature;
            }
        }

        return priced ? priced : free;
    }
}

namespace BotQuestDetail
{
    std::vector<std::pair<uint32, uint32>> GetSmartGossipSelects(Creature* creature)
    {
        std::vector<std::pair<uint32, uint32>> selects;
        if (!creature || creature->GetAIName() != "SmartAI")
            return selects;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.event.type == SMART_EVENT_GOSSIP_SELECT)
                selects.emplace_back(holder.event.gossip.sender, holder.event.gossip.action);
        return selects;
    }
}

namespace
{
    /// A gossip creature whose options a C++ script acts on (its AI's OnGossipSelect): no SmartAI row
    /// lists them, so only the guide's `|gossip <GossipOptionID>` names the option to pick.
    bool IsCppGossipCreature(Creature const* creature)
    {
        return creature && creature->IsGossip() && creature->GetScriptId() && creature->GetAIName() != "SmartAI";
    }
}

namespace BotQuestDetail
{
    bool StepNamesGossipOption(BotGuideStep const& step)
    {
        return step.GossipOptionId != 0 || !step.GossipOptionText.empty();
    }
}

namespace
{
    /// The gossip menu the creature shows this bot holds the option the step names (by id or text).
    bool CreatureOffersStepOption(Player const* bot, Creature const* creature, BotGuideStep const& step)
    {
        if (!StepNamesGossipOption(step))
            return false;
        for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(bot->GetGossipMenuForSource(creature)))
            if ((step.GossipOptionId && item.GossipOptionID == step.GossipOptionId)
                || (!step.GossipOptionText.empty() && item.OptionText == step.GossipOptionText))
                return true;
        return false;
    }
}

namespace BotQuestDetail
{
    bool StepGossipOptionGivesCredit(Player* bot, BotGuideStep const& step)
    {
        if ((step.Action != BotGuideAction::Talk && step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob)
            || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || !StepNamesGossipOption(step)
            || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE || !CreatureEntryIsSpawned(step.NpcId))
            return false;
        CreatureTemplate const* npc = sObjectMgr->GetCreatureTemplate(step.NpcId);
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (!npc || !npc->ScriptID || !own || bot->IsQuestObjectiveComplete(step.QuestId, own->ID))
            return false;
        if (own->Type == QUEST_OBJECTIVE_CRITERIA_TREE)
            return ScriptedGossipCreditsCriteriaTree(step.NpcId, uint32(own->ObjectID));
        return own->Type == QUEST_OBJECTIVE_MONSTER && !CreatureEntryIsSpawned(uint32(own->ObjectID));
    }
}

namespace
{
    /// The option of the bot's open gossip menu the step names - by its `|gossip N` GossipOptionID
    /// (Zygor's `Select _"I'm ready."_ |gossip 122851`), else by its `Select _"<text>"_`; nullptr when the
    /// step names none or the menu does not offer it. \a pickedBy gets the matcher that picked.
    GossipMenuItem const* FindStepGossipOption(Player* bot, BotGuideStep const& step, char const** pickedBy = nullptr)
    {
        if (!bot || !StepNamesGossipOption(step))
            return nullptr;
        return FindGossipOptionByIdOrText(bot->PlayerTalkClass->GetGossipMenu(), step.GossipOptionId, step.GossipOptionText, pickedBy);
    }

    /// How many options a gossip walk picks in the submenus behind the first pick.
    constexpr uint32 BOT_GOSSIP_SUBMENU_MAX_PICKS = 4;

    /// The option of the bot's open gossip menu that leads, through ActionMenuID, to a submenu option \a npc's SmartAI
    /// answers with the kill credit of one of \a questId's open MONSTER objectives, within
    /// BOT_GOSSIP_SUBMENU_MAX_PICKS submenus, the shortest path first. Priced options are not followed. nullptr when no
    /// option leads to a credit.
    GossipMenuItem const* FindGossipSubmenuCreditOption(Player* bot, Creature* npc, uint32 questId)
    {
        Quest const* quest = bot && npc ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest)
            return nullptr;
        std::vector<uint32> entries;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && !bot->IsQuestObjectiveComplete(questId, objective.ID))
                entries.push_back(uint32(objective.ObjectID));
        if (entries.empty())
            return nullptr;

        GossipMenu const& shown = bot->PlayerTalkClass->GetGossipMenu();
        std::set<uint32> visited = { shown.GetMenuId() };
        // The menus of one depth, each with the shown menu's option that leads to it.
        std::vector<std::pair<uint32, GossipMenuItem const*>> level;
        for (GossipMenuItem const& item : shown.GetMenuItems())
            if (!item.BoxMoney && item.ActionMenuID && visited.insert(item.ActionMenuID).second)
                level.emplace_back(item.ActionMenuID, &item);

        for (uint32 depth = 0; depth < BOT_GOSSIP_SUBMENU_MAX_PICKS && !level.empty(); ++depth)
        {
            std::vector<std::pair<uint32, GossipMenuItem const*>> next;
            for (auto const& [menuId, first] : level)
                for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                {
                    if (item.BoxMoney || !item.Conditions.Meets(bot, npc))
                        continue;
                    if (SmartGossipSelectCredits(bot, npc, menuId, item.OrderIndex, entries))
                        return first;
                    if (item.ActionMenuID && visited.insert(item.ActionMenuID).second)
                        next.emplace_back(item.ActionMenuID, first);
                }
            level = std::move(next);
        }
        return nullptr;
    }

    /// What FollowGossipSubmenus picked: the menus it went through and the last option it selected.
    struct GossipSubmenuWalk
    {
        uint32 Picks = 0;
        uint32 LastMenu = 0;
        int32 LastGossipOptionId = 0;
        std::string LastOptionText;
    };

    /// After a pick opened a submenu of \a npc (`Select _"What do you mean, "high quality"?"_` ->
    /// `Select _"What do you want to give Miguel?"_` -> `Select _"I will find these for you."_`), keep picking as a
    /// client's player clicks through it: the option the NPC's SmartAI acts on in the shown menu, else the option that
    /// leads to a submenu crediting the quest, else the menu's only option that opens a menu not shown yet. Stops once
    /// \a questId's objective total moves, at a menu already shown, at a menu with no such option, or after
    /// BOT_GOSSIP_SUBMENU_MAX_PICKS picks. \a firstMenu is the menu the first pick was made in.
    GossipSubmenuWalk FollowGossipSubmenus(Player* bot, Creature* npc, uint32 firstMenu, uint32 questId, int32 before)
    {
        GossipSubmenuWalk walk;
        if (!bot || !npc)
            return walk;
        std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
        std::set<uint32> shown = { firstMenu };
        for (uint32 depth = 0; depth < BOT_GOSSIP_SUBMENU_MAX_PICKS; ++depth)
        {
            if (!bot->IsInWorld() || GetQuestObjectiveTotal(bot, questId) != before)
                break;
            GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
            uint32 const shownMenu = menu.GetMenuId();
            if (!shownMenu || menu.Empty() || !shown.insert(shownMenu).second)
                break;

            // A row naming the option's index exactly wins over a row whose action 0 matches any option: SmartAI
            // fires a gossip-select row only for that index, so a quiz's right answer at index 0 is not the wildcard.
            GossipMenuItem const* pick = nullptr;
            GossipMenuItem const* exact = nullptr;
            for (GossipMenuItem const& item : menu.GetMenuItems())
                for (auto const& [sender, action] : selects)
                    if (sender == shownMenu && (!action || action == item.OrderIndex))
                    {
                        pick = &item;
                        if (action == item.OrderIndex && !exact)
                            exact = &item;
                    }
            if (exact)
                pick = exact;
            if (!pick)
                pick = FindGossipSubmenuCreditOption(bot, npc, questId);
            if (!pick && menu.GetMenuItemCount() == 1)
            {
                GossipMenuItem const& only = menu.GetMenuItems().front();
                if (only.ActionMenuID && !shown.contains(only.ActionMenuID))
                    pick = &only;
            }
            if (!pick)
                break;

            walk.LastMenu = shownMenu;
            walk.LastGossipOptionId = pick->GossipOptionID;
            walk.LastOptionText = pick->OptionText;
            ++walk.Picks;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = pick->GossipOptionID;
            select.GossipID = int32(shownMenu);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        }
        return walk;
    }
}

bool BotQuestMgr::TalkByGossip(Player* bot, State& state, uint32 questId, Creature* npc)
{
    constexpr uint32 SCRIPT_CREDIT_WAIT_MS = 3000;

    if (!npc->IsGossip())
        return false;
    bool const scripted = npc->GetScriptId() || npc->GetAIName() == "SmartAI";
    uint32 const now = getMSTime();
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    if (state.TalkGossipNpc == npc->GetGUID() && state.TalkGossipStep == state.Step && state.TalkGossipTotal == before)
        return scripted && getMSTimeDiff(state.TalkGossipMs, now) < SCRIPT_CREDIT_WAIT_MS;

    if (bot->isMoving())
        bot->StopMoving();
    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    int32 pickedOption = 0;
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
        uint32 const menuId = menu.GetMenuId();
        GossipMenuItem const* pick = nullptr;
        if (state.Route && state.Step < state.Route->Steps.size())
            if (BotGuideStep const& row = state.Route->Steps[state.Step];
                row.NpcId == npc->GetEntry() || (row.Action == BotGuideAction::Cast && !row.NpcId))
                pick = FindStepGossipOption(bot, row);
        for (GossipMenuItem const& item : menu.GetMenuItems())
            if (!pick && !item.BoxMoney && SmartGossipSelectCredits(bot, npc, menuId, item.OrderIndex, { npc->GetEntry() }, /*talk*/ true))
                pick = &item;
        if (pick)
        {
            pickedOption = pick->GossipOptionID;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = pickedOption;
            select.GossipID = int32(menuId);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        }
    }
    bot->PlayerTalkClass->SendCloseGossip();

    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("talk", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "interacted")
        .Str("kind", "talk_gossip").Int("gossip_option_id", pickedOption).Int("total_from", before).Int("total_to", after).Emit();
    state.TalkGossipNpc = npc->GetGUID();
    state.TalkGossipStep = state.Step;
    state.TalkGossipMs = now;
    state.TalkGossipTotal = after;
    return scripted || after != before;
}

bool BotQuestMgr::CreditCastRowGossip(Player* bot, State& state, BotGuideStep const& step)
{
    if (step.Action != BotGuideAction::Cast || !step.GossipOptionId || !step.QuestId || step.ObjectiveIndex < 1
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || bot->IsQuestObjectiveComplete(step.QuestId, own->ID))
        return false;

    // The spell only opens the creature's gossip on the client: the option of the creature beside the row is the credit.
    auto const& index = GetSaiCreditIndex();
    auto const sources = index.find(uint32(own->ObjectID));
    if (sources == index.end())
        return false;
    std::vector<uint32> talkers;
    for (SaiCreditSource const& source : sources->second)
        if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && std::ranges::find(talkers, uint32(source.second)) == talkers.end())
            talkers.push_back(uint32(source.second));
    if (talkers.empty())
        return false;

    Creature* npc = nullptr;
    for (Creature* const creature : NearestOfEachEntry(bot, talkers, BOT_CREATURE_SEARCH_RANGE, true))
        if (creature && creature->IsGossip() && bot->InSamePhase(creature) && (!npc || bot->GetDistance(creature) < bot->GetDistance(npc)))
            npc = creature;
    if (!npc)
        return false;

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") for the cast row's gossip option " + std::to_string(step.GossipOptionId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }
    return TalkByGossip(bot, state, step.QuestId, npc);
}

bool BotQuestMgr::CreditTalkToObjective(Player* bot, State& state, uint32 questId, BotGuideStep const* row)
{
    if (!bot || !questId)
        return false;

    uint32 npcEntry = 0;
    if (!FindIncompleteTalkToObjective(bot, questId, npcEntry, row))
        return false;

    // Already tried and refused for this step (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Creature* npc = bot->FindNearestCreature(npcEntry, BOT_NPC_SEARCH_RANGE, true);
    if (!npc)
    {
        // A creature whose spawns are all in a phase the bot does not hold cannot be
        // reached by the search: the ledger names it.
        if (std::string const phased = DescribePhasedAway(bot, "creature", npcEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        // The guide's own point is where Zygor says to go for the objective, so
        // the step's hint handling (or the route's next step) takes over.
        BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(npcEntry) + " within "
            + std::to_string(uint32(BOT_NPC_SEARCH_RANGE)) + " yd to talk to for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    // A creature that offers this bot a spell click is talked to by that click (Unit::HandleSpellClick credits the
    // objective once the click's spell is cast): the click path (CreditNpcGossipObjective) does it, so the click's ride
    // or summon happens as it does for a client.
    if (npc->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(npc->GetEntry()))
            if (info.IsFitToRequirements(bot, npc)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(npc->GetEntry(), info.spellId, bot, npc))
            {
                BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npcEntry)
                    + ") offers a spell click: the click is the talk for quest " + std::to_string(questId));
                return false;
            }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npcEntry) + ") to talk for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(npc))) + " yd away");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    state.LastInteractNpcId = npcEntry;

    // The creature's gossip, opened as a client opens it, gives the credit where its script or its option does.
    if (TalkByGossip(bot, state, questId, npc))
        return true;

    // The core's own credit call for a TALKTO objective, which is what a client's
    // interaction ends up doing (a quest script's TALK event calls exactly this).
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    bot->TalkedToCreature(npcEntry, npc->GetGUID());
    {
        int32 const after = GetQuestObjectiveTotal(bot, questId);
        InteractEv("talk", bot, state, npcEntry, npc->GetGUID(), questId, after == before ? "credits_nothing" : "credited")
            .Str("kind", "talked_to").Int("total_from", before).Int("total_to", after).Emit();
    }
    ReportDirectCredit(bot, state, npc, questId, "talked_to", before);

    // The core credited nothing (the objective is sequenced behind an incomplete
    // one, or not completable yet): do not repeat the talk every tick.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        state.ObjectiveCreditStalled = true;
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", "talk_objective_credited_nothing")
            .Str("then", "kept").UInt("entry", npcEntry).Emit();
        BOT_QUEST_DIAG(bot, state, "talking to " + std::to_string(npcEntry) + " credited nothing for quest "
            + std::to_string(questId) + " (objective sequenced or not completable)");
        return false;
    }

    return true;
}

QuestObjective const* BotQuestMgr::OpenGossipCreatureObjective(Player* bot, BotGuideStep const& step)
{
    if (!bot || step.Action != BotGuideAction::Objective || !step.QuestId || step.ObjectiveIndex < 1 || step.NpcId
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0 || objective->StorageIndex < 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        return nullptr;

    // The creature's own SmartAI gives its own entry's credit, and the creature opens a gossip: the client's click on
    // it, or the option the row names, is the interaction.
    uint32 const entry = uint32(objective->ObjectID);
    CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
    if (!creatureTemplate || !(creatureTemplate->npcflag & UNIT_NPC_FLAG_GOSSIP))
        return nullptr;
    auto const& index = GetSaiCreditIndex();
    auto const sources = index.find(entry);
    if (sources == index.end() || std::ranges::none_of(sources->second, [entry](SaiCreditSource const& source)
        {
            return source.first == SMART_SCRIPT_TYPE_CREATURE && source.second == int32(entry);
        }))
        return nullptr;
    return objective;
}

bool BotQuestMgr::AwaitGossipCreature(Player* bot, State& state, BotGuideStep const& step, uint32 entry)
{
    // The spawns this far from the row's point are the row's: the entry's others belong to another place.
    constexpr float ROW_SPAWN_YD = 300.0f;
    // A spawn this near was seen standing empty: the search reaches farther than it.
    constexpr float SEEN_EMPTY_YD = 60.0f;
    // A spawn found empty this long ago is visited again.
    constexpr uint32 NEW_ROUND_MS = MINUTE * IN_MILLISECONDS;

    Position point = bot->GetPosition();
    bool hasPoint = false;
    if (step.HasCoordinate())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        hasPoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
        if (hasPoint)
        {
            DryStandPoint(bot, state, x, y, z);
            point.Relocate(x, y, z);
        }
    }

    uint32 const now = getMSTime();
    if (state.HuntSpawnStep != state.Step || state.HuntSpawnItemId != entry)
    {
        state.HuntSpawnStep = state.Step;
        state.HuntSpawnItemId = entry;
        state.HuntEmptiedSpawns.clear();
    }
    std::erase_if(state.HuntEmptiedSpawns, [now](State::HuntSpawnPoint const& spawn) { return getMSTimeDiff(spawn.Ms, now) >= NEW_ROUND_MS; });

    BotCreatureSpawnPoint const* next = nullptr;
    bool spawned = false;
    for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
    {
        if (spawn.Map != bot->GetMapId() || point.GetExactDist2d(spawn.X, spawn.Y) > ROW_SPAWN_YD)
            continue;
        spawned = true;
        if (IsEmptiedHuntSpawn(state, spawn.X, spawn.Y, spawn.Z))
            continue;
        if (bot->GetExactDist2d(spawn.X, spawn.Y) <= SEEN_EMPTY_YD)
            RememberEmptiedHuntSpawnPoint(state, spawn.X, spawn.Y, spawn.Z);
        else if (!next || bot->GetExactDist2d(spawn.X, spawn.Y) < bot->GetExactDist2d(next->X, next->Y))
            next = &spawn;
    }
    // Only a script brings the creature: the row's other ways to its credit go on.
    if (!spawned)
        return false;

    state.CurrentQuest = step.QuestId;
    if (next && HuntSpawnUnreached(bot, state, next->X, next->Y, next->Z))
    {
        RememberEmptiedHuntSpawnPoint(state, next->X, next->Y, next->Z);
        return true;
    }
    if (next)
    {
        BOT_QUEST_DIAG(bot, state, "no gossip creature " + std::to_string(entry) + " in reach; walking to its next spawn");
        WalkToTarget(bot, state, next->X, next->Y, next->Z);
        return true;
    }
    if (state.BoundWaitStep != state.Step)
    {
        state.BoundWaitStep = state.Step;
        GuideEv("step", "hold", bot, state).Str("kind", "wait_respawn").UInt("quest", step.QuestId).UInt("entry", entry)
            .UInt("respawn_s", BotQuestDetail::GossipHelloCreditRespawnS(entry)).UInt("budget_ms", StepInteractionTimeout(bot, step)).Emit();
    }
    BOT_QUEST_DIAG(bot, state, "every spawn of gossip creature " + std::to_string(entry) + " is empty; waiting for a respawn");
    if (hasPoint)
        WalkToTarget(bot, state, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
    return true;
}

bool BotQuestMgr::GossipObjectiveCreature(Player* bot, State& state, BotGuideStep const& step)
{
    if (state.ObjectiveCreditStalled)
        return false;
    QuestObjective const* const objective = OpenGossipCreatureObjective(bot, step);
    if (!objective)
        return false;
    uint32 const entry = uint32(objective->ObjectID);

    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, entry, BOT_OBJECTIVE_GOSSIP_RANGE);
    Creature* npc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || creature->IsInCombat())
            continue;
        if (!npc || bot->GetDistance(creature) < bot->GetDistance(npc))
            npc = creature;
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no gossip creature " + std::to_string(entry) + " within "
            + std::to_string(uint32(BOT_OBJECTIVE_GOSSIP_RANGE)) + " yd for the row's objective " + std::to_string(objective->ID));
        return AwaitGossipCreature(bot, state, step, entry);
    }

    state.CurrentQuest = step.QuestId;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(entry)
            + ") to open its gossip for the row's objective " + std::to_string(objective->ID));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_OBJECTIVE_GOSSIP_RETRY_MS)
        return true;

    // The previous hello's credit has landed by now: a rise of the total starts a new streak.
    int32 const total = GetQuestObjectiveTotal(bot, step.QuestId);
    if (state.ObjectiveGossipTries && total > state.ObjectiveGossipTotal)
        state.ObjectiveGossipTries = 0;
    if (state.ObjectiveGossipTries >= BOT_OBJECTIVE_GOSSIP_MAX_TRIES)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("talk", bot, state, entry, npc->GetGUID(), step.QuestId, "credits_nothing").Str("kind", "objective_gossip")
            .UInt("objective", objective->ID).UInt("tries", state.ObjectiveGossipTries).Emit();
        return false;
    }

    state.LastPaidGossipMs = now;
    state.ObjectiveGossipTotal = total;
    ++state.ObjectiveGossipTries;
    if (bot->isMoving())
        bot->StopMoving();

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    // The menu's option the row names (`|gossip N`) gives the credit when the hello alone does not.
    char const* pickedBy = "";
    int32 pickedOption = 0;
    if (GetQuestObjectiveTotal(bot, step.QuestId) == total)
        if (GossipMenuItem const* option = FindStepGossipOption(bot, step, &pickedBy))
        {
            pickedOption = option->GossipOptionID;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = pickedOption;
            select.GossipID = int32(bot->PlayerTalkClass->GetGossipMenu().GetMenuId());
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        }
    bot->PlayerTalkClass->SendCloseGossip();

    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("talk", bot, state, entry, npc->GetGUID(), step.QuestId, after > total ? "credited" : "interacted")
        .Str("kind", "objective_gossip").UInt("objective", objective->ID).Int("gossip_option_id", pickedOption)
        .Str("picked_by", pickedBy).Int("total_from", total).Int("total_to", after).Emit();
    if (bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        Advance(bot, state);
    return true;
}

namespace
{
    /// Whether the creature entry's SmartAI gossip hello gives the kill credit \a id, or with \a item the item \a id
    /// (directly or along the hello row's link chain). With \a bot and \a creature, only a hello row whose SMART_EVENT
    /// conditions the bot meets on that creature counts.
    bool GossipHelloGives(uint32 entry, uint32 id, QuestObjectiveType type, Player const* bot, Creature const* creature)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI" || !(creatureTemplate->npcflag & UNIT_NPC_FLAG_GOSSIP))
            return false;
        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
        auto credits = [id, type](SmartScriptHolder const& holder)
        {
            if (type == QUEST_OBJECTIVE_ITEM)
                return holder.action.type == SMART_ACTION_ADD_ITEM && holder.action.item.entry == id;
            if (type == QUEST_OBJECTIVE_KILL_WITH_LABEL)
            {
                SpellInfo const* const spell = holder.action.type == SMART_ACTION_INVOKER_CAST
                    ? sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE) : nullptr;
                return spell && std::ranges::any_of(spell->GetEffects(), [id](SpellEffectInfo const& effect)
                {
                    return (effect.IsEffect(SPELL_EFFECT_KILL_CREDIT_LABEL_1) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT_LABEL_2))
                        && uint32(effect.MiscValue) == id;
                });
            }
            // The hello casts the quest's credit spell at the player, or has the player cast it.
            if (holder.action.type == SMART_ACTION_INVOKER_CAST
                || (holder.action.type == SMART_ACTION_CAST && holder.target.type == SMART_TARGET_ACTION_INVOKER))
                return SpellCreditsEntry(holder.action.cast.spell, id);
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == id;
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_HELLO || holder.event.gossipHello.filter == 2)
                continue;
            if (bot && creature && !sConditionMgr->IsObjectMeetingSmartEventConditions(holder.entryOrGuid, holder.event_id,
                    holder.source_type, bot, creature))
                continue;
            if (credits(holder))
                return true;
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }
        return false;
    }

    /// Whether a gossip hello of \a creature that is open for \a bot casts a spell on it: the first click of a pair, whose
    /// aura the crediting hello of another creature asks for.
    bool GossipHelloCastsOnBot(Creature const* creature, Player const* bot)
    {
        if (creature->GetCreatureTemplate()->AIName != "SmartAI")
            return false;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);
        return std::ranges::any_of(events, [&](SmartScriptHolder const& hello)
        {
            if (hello.event.type != SMART_EVENT_GOSSIP_HELLO || hello.event.gossipHello.filter == 2
                || !sConditionMgr->IsObjectMeetingSmartEventConditions(hello.entryOrGuid, hello.event_id, hello.source_type, bot, creature))
                return false;
            SmartScriptHolder const* holder = &hello;
            for (uint32 hop = 0; hop < 8; ++hop)
            {
                if (holder->action.type == SMART_ACTION_INVOKER_CAST)
                    return true;
                auto const next = std::ranges::find_if(events,
                    [link = holder->link](SmartScriptHolder const& h) { return link && h.event_id == link; });
                if (next == events.end())
                    return false;
                holder = &*next;
            }
            return false;
        });
    }
}

namespace BotQuestDetail
{
    bool GossipHelloCreditsEntry(uint32 entry, uint32 creditEntry, Player const* bot, Creature const* creature)
    {
        return GossipHelloGives(entry, creditEntry, QUEST_OBJECTIVE_MONSTER, bot, creature);
    }

    std::vector<uint32> RowHelloCreditorsNow(Player* bot, BotGuideStep const& step)
    {
        std::vector<uint32> now;
        if ((step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob) || !step.QuestId || step.ObjectiveIndex < 1
            || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return now;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            || !GetSaiCreditIndex().contains(uint32(own->ObjectID)))
            return now;
        std::vector<uint32> const& creditors = GetKillCreditCreatures(uint32(own->ObjectID));
        std::vector<uint32> const& named = step.NpcEntries();
        // A named creature no player can target (an invisible credit marker) gives the row nothing to act on.
        auto const actsFor = [&creditors](uint32 entry)
        {
            CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
            return std::ranges::find(creditors, entry) != creditors.end() && info && !(info->unit_flags & UNIT_FLAG_UNINTERACTIBLE);
        };
        if (named.empty() || std::ranges::any_of(named, actsFor))
            return now;
        std::vector<uint32> friendly;
        for (SaiCreditSource const& source : GetSaiCreditIndex().at(uint32(own->ObjectID)))
            if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && GossipHelloCreditsEntry(uint32(source.second), uint32(own->ObjectID)))
                friendly.push_back(uint32(source.second));
        if (friendly.empty())
            return now;
        for (Creature* const creature : NearestOfEachEntry(bot, friendly, BOT_CREATURE_SEARCH_RANGE, true))
            if (creature && !bot->IsValidAttackTarget(creature) && GossipHelloCreditsEntry(creature->GetEntry(), uint32(own->ObjectID), bot, creature))
                now.push_back(creature->GetEntry());
        return now;
    }

    std::vector<Creature*> HelloTargetGuards(Player* bot, Creature const* target)
    {
        constexpr float GUARD_SEARCH_YD = 50.0f;
        struct Guard
        {
            Player const* Bot;
            G3D::Vector3 At;
            bool operator()(Creature* c) const
            {
                float yd = 0.0f;
                return BotAggroMap::IsThreat(c, Bot) && BotAggroMap::CoversPoint(c, c->GetPosition(), Bot, At, yd);
            }
        } check{ bot, G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()) };
        std::vector<Creature*> guards;
        Trinity::CreatureListSearcher searcher(target, guards, check);
        Cell::VisitGridObjects(target, searcher, GUARD_SEARCH_YD);
        return guards;
    }
}

std::vector<Creature*> BotQuestMgr::FightableHelloGuards(Player* bot, State& state, Creature const* target)
{
    std::vector<Creature*> guards = HelloTargetGuards(bot, target);
    std::erase_if(guards, [&](Creature* guard)
    {
        char const* why = "";
        return !BotTargetMgr::IsFightable(bot, guard, &state.LayerHints.EventActors)
            || BotAggroMap::Classify(guard, bot, sBotConfig->Target.MaxLevelAbove, why) != BotAggroMap::Kind::Pullable
            || !WalkableObjective(bot, state, guard);
    });
    return guards;
}

uint32 BotQuestDetail::GossipHelloCreditRespawnS(uint32 creditEntry)
{
    if (!creditEntry)
        return 0;
    static std::mutex cacheMutex;
    static std::unordered_map<uint32, uint32> cache;
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto itr = cache.find(creditEntry); itr != cache.end())
            return itr->second;
    }

    // The longest respawn among the creatures whose hello gives the credit: their spawns' own respawn time and the
    // respawn their script forces when it despawns them.
    std::vector<uint32> sources;
    auto const& index = GetSaiCreditIndex();
    if (auto const found = index.find(creditEntry); found != index.end())
        for (SaiCreditSource const& source : found->second)
            if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && GossipHelloCreditsEntry(uint32(source.second), creditEntry)
                && std::ranges::find(sources, uint32(source.second)) == sources.end())
                sources.push_back(uint32(source.second));
    uint32 respawnS = 0;
    if (!sources.empty())
    {
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            if (std::ranges::find(sources, data.id) != sources.end() && data.spawntimesecs > 0)
                respawnS = std::max(respawnS, uint32(data.spawntimesecs));
        for (uint32 source : sources)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(source), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.GetActionType() == SMART_ACTION_FORCE_DESPAWN)
                    respawnS = std::max(respawnS, holder.action.forceDespawn.forceRespawnTimer);
    }
    std::lock_guard<std::mutex> lock(cacheMutex);
    cache.emplace(creditEntry, respawnS);
    return respawnS;
}

bool BotQuestMgr::GossipHelloCreditsStepObjective(uint32 entry, BotGuideStep const& step)
{
    Quest const* quest = step.QuestId && step.ObjectiveIndex > 0 ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    return objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
        && GossipHelloCreditsEntry(entry, uint32(objective->ObjectID));
}

bool BotQuestMgr::CreditGossipHelloProxyObjective(Player* bot, State& state, BotGuideStep const& step,
    std::function<bool()> const& refuseHello, float pointRadius)
{
    if (!bot || !step.QuestId || step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    // A MONSTER objective is credited by a hello that gives its kill credit, an ITEM objective by a hello that adds
    // its item, a KILL_WITH_LABEL objective by a hello whose spell gives the label's credit.
    if (!objective || (objective->Type != QUEST_OBJECTIVE_MONSTER && objective->Type != QUEST_OBJECTIVE_ITEM
            && objective->Type != QUEST_OBJECTIVE_KILL_WITH_LABEL) || objective->ObjectID <= 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID) || !bot->IsQuestObjectiveCompletable(step.QuestId, objective->ID))
        return false;
    bool const itemObjective = objective->Type == QUEST_OBJECTIVE_ITEM;
    uint32 const creditEntry = uint32(objective->ObjectID);
    bool const labelObjective = objective->Type == QUEST_OBJECTIVE_KILL_WITH_LABEL;
    auto const gives = [creditEntry, type = QuestObjectiveType(objective->Type)](uint32 entry, Player const* player = nullptr, Creature const* creature = nullptr)
    {
        return GossipHelloGives(entry, creditEntry, type, player, creature);
    };

    // A row whose NPC's hello gives the credit takes any crediting creature; a row whose NPC does not (Zygor names a
    // template that has no script and no spawn) takes only a crediting creature of the same name; a row without an NPC
    // (an `objective` row: "Watch the dialogue") takes any creature whose hello gives it. A row whose NPC does not
    // credit and has no spawn on the bot's map cannot be talked to at all: the crediting creature at the row's point,
    // whatever its name, is the one the objective means.
    bool const rowCredits = step.NpcId && gives(step.NpcId);
    CreatureTemplate const* rowTemplate = step.NpcId ? sObjectMgr->GetCreatureTemplate(step.NpcId) : nullptr;
    uint32 const botMap = bot->GetMapId();
    bool const rowUnspawned = step.NpcId && !rowCredits && std::ranges::none_of(GetCreatureSpawnPoints(step.NpcId),
        [botMap](BotCreatureSpawnPoint const& spawn) { return spawn.Map == botMap; });
    bool const anyName = rowCredits || !step.NpcId || rowUnspawned;
    if (!anyName && (!rowTemplate || rowTemplate->Name.empty()))
        return false;

    // Every creature whose gossip hello gives the same credit stands in for the row's NPC: Zygor names one entry for
    // several distinct creatures at several points.
    std::vector<uint32> entries;
    if (rowCredits)
        entries.push_back(step.NpcId);
    auto const& index = itemObjective ? GetSaiItemIndex() : GetSaiCreditIndex();
    if (auto const sources = index.find(creditEntry); !labelObjective && sources != index.end())
        for (SaiCreditSource const& source : sources->second)
            if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && uint32(source.second) != step.NpcId
                && gives(uint32(source.second)))
            {
                CreatureTemplate const* sourceTemplate = sObjectMgr->GetCreatureTemplate(uint32(source.second));
                if (anyName || (sourceTemplate && rowTemplate && sourceTemplate->Name == rowTemplate->Name))
                    entries.push_back(uint32(source.second));
            }
    // A label counts any of its creatures and no index names them: the row is done at whichever stands nearest to the bot,
    // its own NPC or not.
    bool const anyOfLabel = labelObjective && rowCredits;
    if (anyOfLabel)
    {
        std::vector<Creature*> nearby;
        bot->GetCreatureListWithOptionsInGrid(nearby, BOT_CREATURE_SEARCH_RANGE, FindCreatureOptions());
        for (Creature const* creature : nearby)
            if (creature->IsGossip() && std::ranges::find(entries, creature->GetEntry()) == entries.end() && gives(creature->GetEntry()))
                entries.push_back(creature->GetEntry());
    }
    if (entries.empty())
        return false;

    // The row's point is where the creature it means stands; without one, the bot's own position.
    float px = bot->GetPositionX(), py = bot->GetPositionY(), pz = bot->GetPositionZ();
    bool const hasPoint = sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz);
    float const PROXY_POINT_RADIUS = pointRadius;

    // An entry that is itself an incomplete objective of the quest (the per-creature hidden kill or talk-to objective)
    // is preferred.
    auto ownCreditOpen = [&](uint32 entry)
    {
        for (QuestObjective const& other : quest->GetObjectives())
            if ((other.Type == QUEST_OBJECTIVE_MONSTER || other.Type == QUEST_OBJECTIVE_TALKTO) && uint32(other.ObjectID) == entry
                && !bot->IsQuestObjectiveComplete(step.QuestId, other.ID))
                return true;
        return false;
    };

    Creature* npc = nullptr;
    bool npcOpen = false;
    float npcDist = 0.0f;
    auto const pick = [&](float radius, bool firstOfPair = false)
    {
        for (uint32 entry : entries)
        {
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, entry, BOT_NPC_SEARCH_RANGE);
            bool const open = ownCreditOpen(entry);
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !creature->IsGossip() || !TalksTo(bot, creature) || !bot->InSamePhase(creature)
                    || creature->IsInCombat())
                    continue;
                float const dist = anyOfLabel ? bot->GetExactDist(creature)
                    : std::hypot(creature->GetPositionX() - px, creature->GetPositionY() - py);
                if (anyOfLabel ? !WalkableObjective(bot, state, creature) : (hasPoint && dist > radius))
                    continue;
                // A creature whose crediting hello row is condition-gated off for the bot gives no credit.
                if (firstOfPair ? !GossipHelloCastsOnBot(creature, bot) : !gives(entry, bot, creature))
                    continue;
                if (!npc || (open && !npcOpen) || (open == npcOpen && dist < npcDist))
                {
                    npc = creature;
                    npcOpen = open;
                    npcDist = dist;
                }
            }
        }
    };
    pick(PROXY_POINT_RADIUS);
    // Every crediting hello is gated off: the creature whose hello gives the bot what the others ask for comes first.
    bool const firstOfPair = !npc && !itemObjective && !labelObjective;
    if (firstOfPair)
        pick(PROXY_POINT_RADIUS, /*firstOfPair*/ true);
    // An `objective` row naming no creature whose point has no crediting creature within reach takes the nearest
    // crediting creature in grid range: the point is where the guide stood, not where the creatures are.
    if (!npc && step.Action == BotGuideAction::Objective && !step.NpcId && hasPoint)
        pick(BOT_NPC_SEARCH_RANGE);
    float searchedRadius = PROXY_POINT_RADIUS;
    // A talk row whose own NPC gives the credit, with none standing within the point radius, takes a crediting creature
    // within the range HoldByUnusableTalkTarget sees the NPC in: the row never holds beside an NPC whose hello would
    // credit it.
    if (!npc && hasPoint && rowCredits && step.Action == BotGuideAction::Talk && PROXY_POINT_RADIUS < BOT_CREATURE_SEARCH_RANGE)
    {
        searchedRadius = BOT_CREATURE_SEARCH_RANGE;
        pick(searchedRadius);
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no gossip creature crediting " + std::to_string(creditEntry) + " within "
            + std::to_string(uint32(searchedRadius)) + " yd of the row's point for objective " + std::to_string(objective->ID));
        return false;
    }

    state.CurrentQuest = step.QuestId;
    state.BoundWaitStep = UINT32_MAX;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to open its gossip, which credits " + std::to_string(creditEntry) + " for objective " + std::to_string(objective->ID));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;
    if (refuseHello && refuseHello())
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
    state.LastInteractNpcId = npc->GetEntry();
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    bot->PlayerTalkClass->SendCloseGossip();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    // The spell of the first hello runs out: the crediting hello follows without the pause between hellos.
    state.PairHello = firstOfPair;
    if (firstOfPair)
        state.LastPaidGossipMs = 0;
    InteractEv("talk", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "interacted")
        .Str("kind", "gossip_hello_proxy").UInt("objective", objective->ID).UInt("credit", creditEntry).Bool("item", itemObjective)
        .Int("total_from", before).Int("total_to", after).Emit();
    if (!firstOfPair)
        state.LastObjectiveCreditMs = getMSTime();
    // A label's credit is the hello itself: nothing follows it that the next talk has to wait for.
    if (anyOfLabel && after != before)
        state.BoundTalkDirectMs = state.LastObjectiveCreditMs;
    return true;
}

bool BotQuestMgr::CreditGossipHelloRowObjective(Player* bot, State& state, BotGuideStep const& step, bool forgetRow)
{
    auto const paceHello = [&]() -> bool
    {
        uint32 const now = getMSTime();
        if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_OBJECTIVE_GOSSIP_RETRY_MS)
            return true;
        int32 const total = GetQuestObjectiveTotal(bot, step.QuestId);
        if (state.ObjectiveGossipTries && total > state.ObjectiveGossipTotal)
            state.ObjectiveGossipTries = 0;
        if (state.ObjectiveGossipTries >= BOT_OBJECTIVE_GOSSIP_MAX_TRIES)
        {
            state.ObjectiveCreditStalled = true;
            InteractEv("talk", bot, state, state.LastInteractNpcId, ObjectGuid::Empty, step.QuestId, "credits_nothing")
                .Str("kind", "gossip_hello_proxy").UInt("tries", state.ObjectiveGossipTries).Emit();
            return true;
        }
        state.LastPaidGossipMs = now;
        state.ObjectiveGossipTotal = total;
        ++state.ObjectiveGossipTries;
        return false;
    };
    if (!CreditGossipHelloProxyObjective(bot, state, step, paceHello))
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr)
        if (bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        {
            if (forgetRow)
                ForgetObjectiveRow(state);
            Advance(bot, state);
        }
    return true;
}

bool BotQuestMgr::CreditGossipObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || !step.HasCoordinate() || state.ObjectiveCreditStalled)
        return false;

    if (state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // Only for an objective the world cannot deliver by killing: a MONSTER row
    // whose creature entry has no spawn anywhere is a credit placeholder (see
    // GetSpawnlessMonsterObjectives).
    std::vector<uint32> spawnless = GetSpawnlessMonsterObjectives(bot, step.QuestId);
    // The row's own objective counts an invisible trigger, and another creature's script gives its credit.
    if (QuestObjective const* const own = step.ObjectiveIndex >= 1
            ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
        own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
        && std::ranges::find(spawnless, uint32(own->ObjectID)) == spawnless.end())
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(uint32(own->ObjectID));
        auto const sources = GetSaiCreditIndex().find(uint32(own->ObjectID));
        if (info && (info->flags_extra & CREATURE_FLAG_EXTRA_TRIGGER) && sources != GetSaiCreditIndex().end()
            && std::ranges::any_of(sources->second, [own](SaiCreditSource const& source)
            {
                return source.first == SMART_SCRIPT_TYPE_CREATURE && source.second != int32(own->ObjectID);
            }))
            spawnless.push_back(uint32(own->ObjectID));
    }
    if (spawnless.empty())
        return false;

    // A free pick is taken only for the row's own objective; a row that names no objective takes any open one.
    std::vector<uint32> freeEntries = spawnless;
    if (step.ObjectiveIndex >= 1)
    {
        freeEntries.clear();
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0
            && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            && std::ranges::find(spawnless, uint32(own->ObjectID)) != spawnless.end())
            freeEntries.push_back(uint32(own->ObjectID));
    }

    // The interaction belongs to the step's own guide point, so wait for the
    // step's own walk to bring the bot near it first. The walk from the point to an
    // NPC and on to the next one stays within the same range.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_PAID_GOSSIP_RANGE)
        return false;

    Creature* npc = FindCreditGossipNpc(bot, spawnless, freeEntries, x, y);
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no crediting gossip NPC with a priced or free option within "
            + std::to_string(uint32(BOT_PAID_GOSSIP_RANGE)) + " yd of the objective point for quest "
            + std::to_string(step.QuestId));
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npc->GetEntry()) + ") for its gossip option for quest " + std::to_string(step.QuestId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    // One attempt per interval; a pick that credits nothing is retried.
    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip window the way a client does (CMSG_TALK_TO_GOSSIP is this
    // client's gossip-open opcode - Opcodes.cpp:1113 - and the handler reads the
    // Legacy `NPC::Hello` form), and read the menu the bot was actually offered:
    // the option to select is the cheapest one that costs money, else a free one
    // the NPC's script answers with the wanted credit.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    GossipMenuItem const* paid = nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.BoxMoney > 0 && (!paid || item.BoxMoney < paid->BoxMoney))
            paid = &item;

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* pick = paid;
    if (!pick && IsFreeGossipSource(bot, npc))
        for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            if (!item.BoxMoney && SmartGossipSelectCredits(bot, npc, menuId, item.OrderIndex, freeEntries))
            {
                pick = &item;
                break;
            }

    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no priced or crediting gossip option for quest " + std::to_string(step.QuestId));
        return false;
    }

    // Copy what the select needs: the handler may re-prepare (and so clear) the
    // menu, which would leave the pointer above dangling.
    int32 const optionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    uint64 const cost = pick->BoxMoney;

    // The core refuses an unaffordable option itself (Player::OnGossipSelect ->
    // HasEnoughMoney), so do not walk the bot into that every tick: give the step
    // up instead.
    if (bot->GetMoney() < cost)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "cannot afford the " + std::to_string(cost) + " copper gossip option of '"
            + npc->GetName() + "' for quest " + std::to_string(step.QuestId));
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The faithful path: the same select a client sends, through the same handler,
    // so the NPC's own script credits whatever the data grants the option - and the
    // core takes the money itself (Player::OnGossipSelect).
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    bool const credited = after != before;
    if (credited)
        state.PaidGossipAttempts = 0;
    else
    {
        // Expected of a priced clue: the credit is a chance per attempt, so this is a bribe that
        // bought nothing (or the objective is sequenced) - the next attempt is due
        // after the retry interval, and the attempt budget is what ends the step.
        BOT_QUEST_DIAG(bot, state, "picked the gossip option of '" + npc->GetName() + "' (entry "
            + std::to_string(npc->GetEntry()) + ", " + std::to_string(cost) + " copper) and quest "
            + std::to_string(step.QuestId) + " credited nothing (attempt " + std::to_string(state.PaidGossipAttempts) + "/"
            + std::to_string(BOT_PAID_GOSSIP_MAX_ATTEMPTS) + ")");
    }

    if (cost)
        InteractEv("use", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, credited ? "paid" : "not_credited")
            .Str("kind", "pay").Str("name", npc->GetName()).UInt("copper", cost)
            .UInt("total_from", before).UInt("total_to", after).Emit();
    else
        InteractEv("use", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, credited ? "credited" : "not_credited")
            .Str("kind", "gossip_select").Str("name", npc->GetName()).UInt("menu", menuId).UInt("option", orderIndex)
            .Int("gossip_option_id", optionId).UInt("total_from", before).UInt("total_to", after).Emit();
    return true;
}

bool BotQuestMgr::CreditGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step, Position const* at /*= nullptr*/)
{
    if (!bot || !step.QuestId || (!at && !step.HasCoordinate()))
        return false;
    // A duel's credit comes from the fight, after its pick: the picks are counted again from each one.
    if (int32 const total = GetQuestObjectiveTotal(bot, step.QuestId); total != state.GossipSelectTotal)
    {
        if (total > state.GossipSelectTotal && state.GossipSelectTotal >= 0)
            state.PaidGossipAttempts = 0;
        state.GossipSelectTotal = total;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip for quest " + std::to_string(step.QuestId) + " given up ("
            + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (at)
        at->GetPosition(x, y, z);
    else if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip: the step point does not resolve on this map");
        return false;
    }

    // The step's own objective (`|q 42782/4`): when it is full the pick is done, and the NPCs whose script credits it are
    // the ones to pick (the duelists of 42782 whose SmartAI gives 108722, not the others of the circle that offer the
    // same "Let's duel." and whose SmartAI gives their own entry).
    QuestObjective const* own = step.ObjectiveIndex >= 1
        ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
    if (own && own->Type != QUEST_OBJECTIVE_MONSTER)
        own = nullptr;
    if (own && bot->GetQuestObjectiveData(*own) >= own->Amount)
    {
        InteractEv("gossip", bot, state, state.LastInteractNpcId, state.GossipSelectNpc, step.QuestId, "credited")
            .Str("kind", "objective_full").UInt("objective", own->ID).UInt("credit_entry", uint32(own->ObjectID)).Emit();
        Advance(bot, state);
        return true;
    }

    // The last pick turned its NPC hostile (a duel: "Let's duel." sets the duelist's faction to one hostile to
    // players and its script gives the credit near death): fight it until the credit lands or it is friendly again.
    if (!state.GossipSelectNpc.IsEmpty())
    {
        Creature* partner = ObjectAccessor::GetCreature(*bot, state.GossipSelectNpc);
        if (partner && partner->IsAlive() && bot->InSamePhase(partner) && bot->IsValidAttackTarget(partner))
        {
            BOT_QUEST_DIAG(bot, state, "fighting '" + partner->GetName() + "' (entry " + std::to_string(partner->GetEntry())
                + ") its gossip pick turned hostile, for quest " + std::to_string(step.QuestId));
            state.AttackTarget = partner->GetGUID();
            EngageObjectiveCreature(bot, state, partner, step.QuestId, 0, true);
            return true;
        }
        if (partner && (partner->IsInCombat() || partner->IsInEvadeMode()))
            return true;    // the fight is ending (the credit is given as it stops combat and evades)
        state.GossipSelectNpc.Clear();
    }

    // The NPC belongs to the step's point: get near it first (the talk leg has no walk of its own), then look around
    // the point - not around the bot, so a walk to one NPC does not leave the area the NPCs are looked for in.
    constexpr float GOSSIP_NPC_RANGE = 30.0f;
    constexpr float GOSSIP_POINT_RANGE = 10.0f;
    bool const onMap = at || !step.HasMapId || bot->GetMapId() == step.MapId;
    bool const pointEmpty = !at && state.GossipPointEmpty;
    if (onMap && !pointEmpty && bot->GetExactDist2d(x, y) > GOSSIP_NPC_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    std::list<Creature*> creatures;
    bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * GOSSIP_NPC_RANGE, FindCreatureOptions());

    uint32 const creditEntry = own ? uint32(own->ObjectID) : 0u;
    auto creditsObjective = [&](Creature const* creature)
    {
        if (!creditEntry)
            return false;
        if (creature->GetEntry() == creditEntry)
            return true;
        // The script's own credit, not the template's KillCredit: a creature the option starts a fight with is held
        // at 1 HP and never dies, so only what its script gives counts (the duelists of 42782 all carry KillCredit1
        // 108722, and those whose SmartAI gives their own entry credit nothing for it).
        auto const& index = GetSaiCreditIndex();
        auto const itr = index.find(creditEntry);
        if (itr == index.end())
            return false;
        for (auto const& [sourceType, entryOrGuid] : itr->second)
            if (sourceType == SMART_SCRIPT_TYPE_CREATURE
                && (entryOrGuid == int32(creature->GetEntry()) || entryOrGuid == -int32(creature->GetSpawnId())))
                return true;
        return false;
    };
    // Rank: credits the step's objective, then offers the step's option, then is the one the step's text names;
    // the nearest to the bot within a rank.
    Creature* npc = nullptr;
    uint32 npcRank = 0;
    Creature* unreachableNpc = nullptr;
    uint32 unreachableRank = 0;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || creature->IsInCombat() || creature->IsInEvadeMode() || creature->GetExactDist2d(x, y) > GOSSIP_NPC_RANGE)
            continue;
        // A C++-scripted gossip NPC has no SmartAI row; the step's `|gossip N` names its option.
        if (GetSmartGossipSelects(creature).empty() && !(StepNamesGossipOption(step) && IsCppGossipCreature(creature)))
            continue;
        bool const credits = creditsObjective(creature);
        bool const named = !step.NpcName.empty() && step.NpcName.find(creature->GetName()) != std::string::npos;
        uint32 const rank = (credits ? 4u : 0u) + (CreatureOffersStepOption(bot, creature, step) ? 2u : 0u) + (named ? 1u : 0u);
        // One a walk does not reach is taken only when no reachable candidate is left: its walk then goes to the
        // routed stall recovery.
        bool const walkable = WalkableObjective(bot, state, creature);
        Creature*& best = walkable ? npc : unreachableNpc;
        uint32& bestRank = walkable ? npcRank : unreachableRank;
        if (!best || rank > bestRank || (rank == bestRank && best->GetGUID() != state.GossipChoice
            && (creature->GetGUID() == state.GossipChoice || bot->GetDistance(creature) < bot->GetDistance(best))))
        {
            best = creature;
            bestRank = rank;
        }
    }
    if (!npc && unreachableNpc)
    {
        npc = unreachableNpc;
        npcRank = unreachableRank;
    }
    if (!npc && onMap && !pointEmpty && bot->GetExactDist2d(x, y) > GOSSIP_POINT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    if (!npc)
    {
        if (!at)
            state.GossipPointEmpty = true;
        BOT_QUEST_DIAG(bot, state, "no friendly gossip NPC with a SmartAI gossip-select row within "
            + std::to_string(uint32(GOSSIP_NPC_RANGE)) + " yd of the step point for quest " + std::to_string(step.QuestId),
            std::to_string(creatures.size()) + " creature(s) looked at, bot at ("
            + std::to_string(int32(bot->GetPositionX())) + ", " + std::to_string(int32(bot->GetPositionY()))
            + "), point " + std::to_string(uint32(bot->GetExactDist2d(x, y))) + " yd, first '"
            + (creatures.empty() ? std::string("-") : creatures.front()->GetName()) + "'");
        return false;
    }

    state.GossipChoice = npc->GetGUID();
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(step.QuestId));
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        // A refused walk holds this NPC unreachable for the step; the next tick picks another candidate.
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip the way a client does, and pick the offered option the
    // NPC's SmartAI acts on (the conditions on the menu decide what is offered).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    // Else the option whose submenus end in the credit.
    if (!pick)
    {
        pick = FindGossipSubmenuCreditOption(bot, npc, step.QuestId);
        if (pick)
            pickedBy = "submenu_credit";
    }

    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest "
            + std::to_string(step.QuestId), "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    int32 const optionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    GossipSubmenuWalk const walk = FollowGossipSubmenus(bot, npc, menuId, step.QuestId, before);

    state.LastInteractNpcId = npc->GetEntry();
    state.GossipSelectNpc = npc->GetGUID();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", optionId).Str("picked_by", pickedBy)
        .Str("option_text", pickText).UInt("submenu_picks", walk.Picks).UInt("last_menu", walk.LastMenu)
        .Int("last_gossip_option_id", walk.LastGossipOptionId).Str("last_option_text", walk.LastOptionText)
        .Int("total_from", before).Int("total_to", after).UInt("rank", npcRank).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    Advance(bot, state);
    return true;
}

bool BotQuestMgr::CreditSameNameGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || !step.HasCoordinate()
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        return false;
    CreatureTemplate const* rowTemplate = sObjectMgr->GetCreatureTemplate(step.NpcId);
    if (!rowTemplate || rowTemplate->Name.empty())
        return false;

    uint32 const creditEntry = uint32(objective->ObjectID);
    auto const& index = GetSaiCreditIndex();
    auto const sources = index.find(creditEntry);
    if (sources == index.end())
        return false;
    bool sameNameSelectCredits = false;
    for (auto const& [sourceType, entryOrGuid] : sources->second)
    {
        if (sameNameSelectCredits)
            break;
        if (sourceType != SMART_SCRIPT_TYPE_CREATURE || entryOrGuid <= 0 || uint32(entryOrGuid) == step.NpcId)
            continue;
        CreatureTemplate const* sourceTemplate = sObjectMgr->GetCreatureTemplate(uint32(entryOrGuid));
        if (!sourceTemplate || sourceTemplate->Name != rowTemplate->Name)
            continue;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(entryOrGuid, SMART_SCRIPT_TYPE_CREATURE))
            if (holder.GetEventType() == SMART_EVENT_GOSSIP_SELECT && holder.GetActionType() == SMART_ACTION_CALL_KILLEDMONSTER
                && holder.action.killedMonster.creature == creditEntry)
            {
                sameNameSelectCredits = true;
                break;
            }
    }
    if (!sameNameSelectCredits)
        return false;
    return CreditGossipSelectObjective(bot, state, step);
}

bool BotQuestMgr::CreditStepQuestSmartGossip(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    if (!bot || !step.NpcId || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The cap counts picks that credited nothing: one spar per credit, six credits for six spars.
    if (int32 const total = GetQuestObjectiveTotal(bot, questId); state.StepGossipTotal >= 0 && total > state.StepGossipTotal)
    {
        state.PaidGossipAttempts = 0;
        state.StepGossipTotal = total;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip of npc " + std::to_string(step.NpcId) + " for quest " + std::to_string(questId)
            + " given up (" + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }
    // The last pick credited nothing at once; what it started (a duel's countdown) is still answering.
    if (state.StepGossipAnswerMs && getMSTimeDiff(state.StepGossipAnswerMs, getMSTime()) < BOT_STEP_GOSSIP_ANSWER_MS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip of npc " + std::to_string(step.NpcId) + " for quest " + std::to_string(questId)
            + ": waiting for the NPC's answer to the last pick");
        return true;
    }
    state.StepGossipAnswerMs = 0;

    // A SmartAI NPC's gossip-select rows name its option; a C++-scripted one is picked by the step's
    // `|gossip N` (blank: the match below finds nothing and says so).
    CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(step.NpcId);
    if (!tmpl || (tmpl->AIName != "SmartAI" && !(StepNamesGossipOption(step) && tmpl->ScriptID)))
        return false;

    // The nearest idle one: alive, friendly, out of combat and not resetting (one that just sparred is evading home).
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* npc = nullptr;
    Creature* unreachableNpc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || creature->IsInCombat() || creature->IsInEvadeMode()
            || creature->HasUnitState(UNIT_STATE_EVADE) || creature->GetExactDist(creature->GetHomePosition()) > 2.0f
            || IsForFighting(bot, creature) || !bot->InSamePhase(creature)
            || (GetSmartGossipSelects(creature).empty() && !(StepNamesGossipOption(step) && IsCppGossipCreature(creature))))
            continue;
        // One a walk does not reach is taken only when no reachable one is left.
        Creature*& best = WalkableObjective(bot, state, creature) ? npc : unreachableNpc;
        if (!best || (best->GetGUID() != state.GossipChoice
            && (creature->GetGUID() == state.GossipChoice || bot->GetDistance(creature) < bot->GetDistance(best))))
            best = creature;
    }
    if (!npc)
        npc = unreachableNpc;
    if (!npc)
        return false;
    state.GossipChoice = npc->GetGUID();

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    // Else the option whose submenus end in the credit.
    if (!pick)
    {
        pick = FindGossipSubmenuCreditOption(bot, npc, questId);
        if (pick)
            pickedBy = "submenu_credit";
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    state.StepGossipTotal = before;
    int32 const pickedOptionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    std::string const text = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    GossipSubmenuWalk const walk = FollowGossipSubmenus(bot, npc, menuId, questId, before);

    state.LastInteractNpcId = npc->GetEntry();
    {
        int32 const afterBound = GetQuestObjectiveTotal(bot, questId);
        if (afterBound != before)
            bot->PlayerTalkClass->SendCloseGossip();    // a client keeps the menu open otherwise
        state.StepGossipAnswerMs = afterBound != before ? 0 : now;
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterBound != before ? "credited" : "credits_nothing")
            .Str("kind", "bound_step").UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", pickedOptionId)
            .Str("picked_by", pickedBy).Str("option_text", text).UInt("submenu_picks", walk.Picks).UInt("last_menu", walk.LastMenu)
            .Int("last_gossip_option_id", walk.LastGossipOptionId).Str("last_option_text", walk.LastOptionText)
            .Int("total_from", before).Int("total_to", afterBound).UInt("attempt", state.PaidGossipAttempts).UInt("attempts_max", BOT_PAID_GOSSIP_MAX_ATTEMPTS).Emit();

        // The pick credited the quest but not the row's own objective, and only another creature's SmartAI gives that
        // objective's credit (a meeting at the end of the walk the option starts): the talk is done, and a later row
        // of the quest goes where that credit lands.
        if (afterBound > before && step.Action == BotGuideAction::Talk && step.ObjectiveIndex >= 1 && state.Route)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(questId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && uint32(own->ObjectID) != step.NpcId
                && !IsGuideQuestObjectiveDone(bot, questId, *own))
            {
                auto const& index = GetSaiCreditIndex();
                auto const sources = index.find(uint32(own->ObjectID));
                bool const elsewhere = sources != index.end() && !sources->second.empty()
                    && std::ranges::all_of(sources->second, [&step](SaiCreditSource const& source)
                    {
                        return source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && uint32(source.second) != step.NpcId;
                    });
                bool laterRow = false;
                for (uint32 i = state.Step + 1; elsewhere && i < state.Route->Steps.size(); ++i)
                {
                    BotGuideStep const& later = state.Route->Steps[i];
                    if (later.QuestId != questId)
                        continue;
                    if (later.Action == BotGuideAction::TurnIn)
                        break;
                    laterRow = true;
                    break;
                }
                // A bound row passes only alone in its group: the group's other rows still have their own work.
                bool loneBound = true;
                if (step.Bound && state.Step < state.Route->Steps.size())
                {
                    auto groupRow = [&](uint32 i) { return i < state.Route->Steps.size() && state.Route->Steps[i].Bound
                        && state.Route->Steps[i].Order == step.Order; };
                    loneBound = !(state.Step > 0 && groupRow(state.Step - 1)) && !groupRow(state.Step + 1);
                }
                if (elsewhere && laterRow && loneBound)
                {
                    GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order)
                        .Str("action", ActionName(step.Action)).Str("kind", "talk_credit_elsewhere").UInt("quest", questId).UInt("entry", npc->GetEntry())
                        .UInt("objective", own->ID).UInt("credit_entry", uint32(own->ObjectID))
                        .Int("credit_source", sources->second.front().second).Emit();
                    // A bound row's Advance holds it until its objective is done; the talk passes its group itself.
                    if (step.Bound)
                        AdvancePastBoundGroup(bot, state);
                    else
                        Advance(bot, state);
                }
            }
    }
    return true;    // what the option starts (a fight) credits later; the talk row repeats while the quest is incomplete
}

GameObject* BotQuestMgr::FindStepZoneExitCaster(Player* bot, BotGuideStep const& step) const
{
    if (!bot || !step.HasComplete || !step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId()))
        return nullptr;

    bool zoneComplete = false;
    for (BotGuideStepCondition const& c : step.Conditions)
        if (c.StepRole == BotGuideStepCondition::Role::Complete)
        {
            if (c.KindId != BotGuideCondKind::AreaZone)
                return nullptr;
            zoneComplete = true;
        }
    if (!zoneComplete || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr))
        return nullptr;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return nullptr;

    constexpr float ZONE_EXIT_CASTER_RANGE = 15.0f;
    std::list<GameObject*> objects;
    bot->GetGameObjectListWithOptionsInGrid(objects, BOT_GAMEOBJECT_SEARCH_RANGE, FindGameObjectOptions());
    GameObject* best = nullptr;
    for (GameObject* go : objects)
    {
        if (go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || !go->isSpawned() || !bot->InSamePhase(go)
            || !go->GetGOInfo()->spellCaster.spell || go->GetExactDist2d(x, y) > ZONE_EXIT_CASTER_RANGE)
            continue;
        if (!best || go->GetExactDist2d(x, y) < best->GetExactDist2d(x, y))
            best = go;
    }
    return best;
}

bool BotQuestMgr::CreditNpcGossipObjective(Player* bot, State& state, BotGuideStep const& step, bool advance)
{
    if (!bot || !step.NpcId || state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // The quest the NPC's credit is for: an incomplete kill/talk objective naming the NPC.
    auto creditsNpc = [bot, &step](uint32 questId) -> bool
    {
        Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->Objectives)
        {
            if (bot->IsQuestObjectiveComplete(slot, quest, objective))
                continue;
            if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                && uint32(objective.ObjectID) == step.NpcId)
                return true;
            // A credit-only creature (no spawn anywhere: "Drowning Watchman Credit" 36450) is credited by the spellclick
            // creature the guide names (36440) when that creature scripts credit (SpellClickCanCreditEntry; a bare ride click does not): the NPC's spell click is the interaction the objective counts.
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && ((GetCreatureSpawnPoints(uint32(objective.ObjectID)).empty()
                        && SpellClickCanCreditEntry(step.NpcId, uint32(objective.ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(objective.ObjectID)))
                && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
                return true;
        }
        return questId == step.QuestId && StepGossipOptionGivesCredit(bot, step);
    };
    uint32 questId = creditsNpc(step.QuestId) ? step.QuestId : 0;
    for (uint16 slot = 0; !questId && slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (uint32 const logged = bot->GetQuestSlotQuestId(slot); logged && creditsNpc(logged))
            questId = logged;
    if (!questId)
    {
        BOT_QUEST_DIAG(bot, state, "spellclick credit: no incomplete objective of a logged quest credits NPC " + std::to_string(step.NpcId));
        return false;
    }

    // The click gave the bot a vehicle kit with a passenger it must deliver (the credit lands once the carrier is
    // out of the water): swim to the next dry anchor of the quest's route, then click the next one.
    if (Vehicle* kit = bot->GetVehicleKit(); kit && kit->IsVehicleInUse() && bot->IsInWater()
        && state.Route && state.Step + 1 < state.Route->Steps.size())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, state.Route->Steps[state.Step + 1], x, y, z))
        {
            BOT_QUEST_DIAG(bot, state, "carrying a passenger in the water: swimming to the next anchor");
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
    }
    else if (Vehicle* carrying = bot->GetVehicleKit(); carrying && carrying->IsVehicleInUse())
        return true;    // out of the water: hold until the passenger's credit lands

    if (state.UsedClickQuest != questId)
    {
        state.UsedClickQuest = questId;
        state.UsedClicks.clear();
        state.ClickChoice.Clear();
        state.ClickCreditUntilMs = 0;
    }
    // The last click's cast has ended and its credit is still due: another creature is not chosen or walked to until it
    // lands or its time is up. The personal clone a click's script summons still offers the click until then.
    if (state.ClickCreditUntilMs && int32(state.ClickCreditUntilMs - getMSTime()) > 0
        && GetQuestObjectiveTotal(bot, questId) == state.ClickCreditTotal)
        return true;
    // A click whose cast credited the quest starts the count of attempts anew: the cap bounds clicks in vain.
    if (state.ClickCreditUntilMs && GetQuestObjectiveTotal(bot, questId) != state.ClickCreditTotal)
        state.PaidGossipAttempts = 0;
    state.ClickCreditUntilMs = 0;
    auto usedClick = [&state](Creature const* c) { return std::ranges::find(state.UsedClicks, c->GetGUID()) != state.UsedClicks.end(); };
    // A spell click the creature offers this bot: its flag, its click row's user type and the row's conditions.
    auto offersClick = [bot](Creature* c)
    {
        if (!c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return false;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.IsFitToRequirements(bot, c)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                return true;
        return false;
    };
    auto clickable = [&](Creature* c)
    {
        return c->IsAlive() && bot->InSamePhase(c) && !usedClick(c) && !IsForFighting(bot, c) && offersClick(c);
    };
    // The water is read in the bot's phase shift: a creature's own one lacks the terrain swap of the bot's quest phase, and
    // reads the dry terrain that swap replaces.
    auto submerged = [bot](Creature const* c)
    {
        return c->GetPositionZ() < bot->GetPositionZ() - 2.0f
            && (bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), {},
                nullptr, c->GetCollisionHeight()) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER));
    };

    // The chosen creature stays the step's target while the bot can click it and walk to it: the nearest one changes along
    // the way to it.
    Creature* chosen = state.ClickChoice.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.ClickChoice);
    if (chosen && (chosen->GetEntry() != step.NpcId || !clickable(chosen)))
        chosen = nullptr;
    Creature* npc = chosen && WalkableObjective(bot, state, chosen) ? chosen : nullptr;
    if (!npc)
    {
        npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
        std::vector<Creature*> candidates;
        if (npc && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
        {
            std::list<Creature*> all;
            bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
            std::ranges::copy_if(all, std::back_inserter(candidates), clickable);
            std::ranges::sort(candidates, {}, [bot](Creature const* c) { return bot->GetExactDist(c); });
        }
        if (!candidates.empty())
        {
            // The nearest one the navmesh path reaches, else the nearest one a walk is not known to miss. With none of
            // those the earlier choice stays.
            Creature* reached = nullptr;
            Creature* walkable = nullptr;
            for (Creature* c : candidates)
            {
                if (!WalkableObjective(bot, state, c))
                    continue;
                if (!walkable)
                    walkable = c;
                if (candidates.size() == 1)
                    break;
                PathGenerator path(bot);
                path.CalculatePath(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), false);
                if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT) || path.GetPath().empty())
                    continue;
                // A creature under water is clicked from above it.
                G3D::Vector3 const& end = path.GetPath().back();
                if ((submerged(c) ? c->GetExactDist2d(end.x, end.y) : c->GetExactDist(end.x, end.y, end.z)) <= BOT_INTERACT_RANGE)
                {
                    reached = c;
                    break;
                }
            }
            npc = reached ? reached : walkable ? walkable : chosen ? chosen : candidates.front();
            state.ClickChoice = npc->GetGUID();
        }
        else if (Creature* const kept = state.GossipChoice.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.GossipChoice);
            kept && kept->GetEntry() == step.NpcId && kept->IsAlive() && kept->IsGossip() && bot->InSamePhase(kept)
            && !IsForFighting(bot, kept) && WalkableObjective(bot, state, kept))
            npc = kept;
    }
    // The nearest one a walk does not reach (held unreachable, or its walk was refused) gives way to the nearest one it
    // does; with none left it stays, and its walk goes to the routed stall recovery.
    if (npc && !WalkableObjective(bot, state, npc))
    {
        std::list<Creature*> all;
        bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
        Creature* reachable = nullptr;
        for (Creature* c : all)
            if (c->IsAlive() && bot->InSamePhase(c) && !usedClick(c) && (c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || c->IsGossip())
                && !IsForFighting(bot, c) && WalkableObjective(bot, state, c) && (!reachable || bot->GetExactDist2d(c) < bot->GetExactDist2d(reachable)))
                reachable = c;
        if (reachable)
            npc = reachable;
    }
    if (!npc || IsForFighting(bot, npc))
    {
        BOT_QUEST_DIAG(bot, state, npc ? "spellclick credit: NPC is an attack target" : "spellclick credit: no live NPC in range");
        return false;
    }

    // The client's right-click on a spellclick NPC (CMSG_SPELL_CLICK -> Unit::HandleSpellClick).
    bool const spellClick = offersClick(npc);

    // A gossip NPC scripted in C++ (its AI's OnGossipSelect) lists no SmartAI option to match: a client's player reads
    // the menu and picks an option, following its submenus.
    bool const scriptedGossip = !spellClick && npc->IsGossip() && GetSmartGossipSelects(npc).empty()
        && npc->GetScriptId() && npc->GetAIName() != "SmartAI";

    // A SmartAI NPC whose gossip hello (its conditions met by this bot) gives an open MONSTER objective's kill credit,
    // on a row that names no option to pick: opening its gossip is the interaction, as a client's click is.
    bool helloCredit = false;
    if (!spellClick && !scriptedGossip && npc->IsGossip() && GetSmartGossipSelects(npc).empty() && !StepNamesGossipOption(step))
        if (Quest const* helloQuest = sObjectMgr->GetQuestTemplate(questId))
            for (QuestObjective const& objective : helloQuest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                    && !bot->IsQuestObjectiveComplete(questId, objective.ID)
                    && GossipHelloCreditsEntry(npc->GetEntry(), uint32(objective.ObjectID), bot, npc))
                {
                    helloCredit = true;
                    break;
                }

    if (!spellClick && !scriptedGossip && !helloCredit && (!npc->IsGossip() || GetSmartGossipSelects(npc).empty()))
    {
        BOT_QUEST_DIAG(bot, state, "spellclick credit: '" + npc->GetName() + "' offers no spell click or gossip to this bot (npcflags "
            + std::to_string(uint64(npc->GetNpcFlags())) + ")");
        return false;
    }

    if (!spellClick)
        state.GossipChoice = npc->GetGUID();

    // An NPC under water well below the bot is clicked from above it: the bot only has to be over it. One on dry ground
    // below the bot is walked to where it stands.
    bool const npcSubmerged = spellClick && submerged(npc);
    bool const overSubmerged = npcSubmerged && bot->GetPositionZ() > npc->GetPositionZ()
        && bot->GetExactDist2d(npc) <= BOT_INTERACT_RANGE;
    // A click spell of melee range is cast only within the core's melee range, measured between the centres and shorter
    // than the interaction range between two small units; the yard kept off it is for a creature that walks on.
    constexpr float MELEE_CLICK_MARGIN_YD = 1.0f;
    bool meleeClick = false;
    if (spellClick && !npcSubmerged)
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(npc->GetEntry()))
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                meleeClick |= (info.castFlags & NPC_CLICK_CAST_CASTER_CLICKER) && !(info.castFlags & NPC_CLICK_CAST_TARGET_CLICKER)
                    && spell->RangeEntry && (spell->RangeEntry->Flags & SPELL_RANGE_MELEE);
    if (meleeClick && bot->GetDistance(npc) <= BOT_INTERACT_RANGE
        && bot->GetExactDist(npc) > bot->GetMeleeRange(npc) - MELEE_CLICK_MARGIN_YD)
    {
        MoveToArriving(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ(), 0.5f, /*allowFly*/ false);
        return true;
    }
    if (!overSubmerged && bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        float const z = npcSubmerged ? std::max(npc->GetPositionZ(), bot->GetPositionZ()) : npc->GetPositionZ();
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), z);
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    if (spellClick)
    {
        if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
            return true;

        if (HoldForLanding(bot, state))
            return true;    // no dismount in the air: wait for the landing
        if (bot->isMoving())
        {
            bot->StopMoving();
            return true;    // a cast time spell is refused to a moving caster: the click goes out from a standstill next tick
        }
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        // The click's cast (Unit::HandleSpellClick's seat -1 path) carries no trigger flags: a mounted bot is refused
        // SPELL_FAILED_NOT_MOUNTED, as on a quest-vehicle ride click.
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        npc->HandleSpellClick(bot);
        NoteClickTeleport(bot, state, npc->GetEntry());
        state.LastInteractNpcId = npc->GetEntry();
        if (Spell const* cast = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
        {
            state.ClickCreditUntilMs = (now + uint32(cast->GetCastTime()) + BOT_PAID_GOSSIP_RETRY_MS) | 1u;
            state.ClickCreditTotal = before;
        }
        {
            int32 const afterClick = GetQuestObjectiveTotal(bot, questId);
            InteractEv("click", bot, state, npc->GetEntry(), npc->GetGUID(), questId,
                afterClick != before ? "credited" : bot->IsNonMeleeSpellCast(false) ? "casting" : "credits_nothing")
                .Str("kind", "spell_click").Int("total_from", before).Int("total_to", afterClick).Emit();
            // A click can land later (a spell's credit): one with no credit yet is not retried on the same creature
            // when another is clickable, and a credited creature is passed over for the next.
            if (state.PaidGossipAttempts >= 1 && afterClick == before && !usedClick(npc))
                state.UsedClicks.push_back(npc->GetGUID());
        }
        // A row whose Zygor `|complete` counts several clicks (`Destroy #5# Damaged Arcane Relics`) holds
        // until that count is met; each click credits one and the next click takes the nearest one still standing.
        if (advance && GetQuestObjectiveTotal(bot, questId) != before
            && (!step.HasComplete || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr)))
            Advance(bot, state);
        return true;    // a credit the click's spell delivers lands on a later tick; retried up to the attempt cap
    }

    if (helloCredit)
    {
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        if (bot->isMoving())
            bot->StopMoving();
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
        hello.Unit = npc->GetGUID();
        bot->GetSession()->HandleGossipHelloOpcode(hello);
        bot->PlayerTalkClass->SendCloseGossip();
        state.LastInteractNpcId = npc->GetEntry();
        int32 const after = GetQuestObjectiveTotal(bot, questId);
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
            .Str("kind", "hello_credit").Int("total_from", before).Int("total_to", after).Emit();
        if (after != before && advance)
            Advance(bot, state);
        return true;    // a hello that credited nothing is retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap
    }

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    if (scriptedGossip)
    {
        // Pick an option at random (a player's choice), follow the submenu it opens, never back to a menu already
        // shown, up to three menus deep; the script's OnGossipSelect runs on each pick as it does for a client.
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        std::set<uint32> shown;
        for (uint32 depth = 0; depth < 3; ++depth)
        {
            uint32 const shownMenu = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
            GossipMenuItemContainer const& items = bot->PlayerTalkClass->GetGossipMenu().GetMenuItems();
            if (!shownMenu || items.empty() || !shown.insert(shownMenu).second)
                break;
            std::vector<GossipMenuItem const*> choices;
            for (GossipMenuItem const& item : items)
                if (!item.ActionMenuID || !shown.contains(item.ActionMenuID))
                    choices.push_back(&item);
            if (choices.empty())
                break;
            // The option the guide names by GossipOptionID, else a player's random choice.
            char const* choiceBy = "random";
            GossipMenuItem const* choice = FindStepGossipOption(bot, step, &choiceBy);
            if (!choice)
                choice = Trinity::Containers::SelectRandomContainerElement(choices);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, "picked")
                .Str("kind", "scripted_pick").Str("picked_by", choiceBy).UInt("menu", shownMenu).UInt("option", choice->OrderIndex).Str("option_text", choice->OptionText).Emit();
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = choice->GossipOptionID;
            select.GossipID = int32(shownMenu);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            if (!bot->IsInWorld() || bot->PlayerTalkClass->GetGossipMenu().GetMenuId() == shownMenu)
                break;
        }
        state.LastInteractNpcId = npc->GetEntry();
        {
            int32 const afterScripted = GetQuestObjectiveTotal(bot, questId);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterScripted != before ? "credited" : "credits_nothing")
                .Str("kind", "scripted").Int("total_from", before).Int("total_to", afterScripted).Emit();
        }
        return true;    // the script's credit may land later (an event, a scene); retried up to the attempt cap
    }

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    if (!pick)
    {
        pick = FindGossipSubmenuCreditOption(bot, npc, questId);
        pickedBy = "submenu_credit";
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    GossipSubmenuWalk const walk = FollowGossipSubmenus(bot, npc, menuId, questId, before);

    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    if (after != before)
        bot->PlayerTalkClass->SendCloseGossip();    // a client keeps the menu open otherwise
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Str("picked_by", pickedBy).Str("option_text", pickText)
        .UInt("submenu_picks", walk.Picks).UInt("last_menu", walk.LastMenu).Int("last_gossip_option_id", walk.LastGossipOptionId)
        .Int("total_from", before).Int("total_to", after).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    if (advance)
        Advance(bot, state);
    return true;
}

bool BotQuestMgr::SummonByTalk(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 GROUP_WAIT_MS = 120000;
    constexpr float GROUP_NEAR_YD = 8.0f;
    constexpr uint32 SMALL_PARTS = 4;
    constexpr float GROUP_COMING_YD = 1500.0f;
    Quest const* const quest = step.QuestId && step.ObjectiveIndex >= 1 ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
    QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE || bot->IsQuestObjectiveComplete(step.QuestId, own->ID))
        return false;
    uint32 const npcEntry = SummoningTalkNpc(*own, step.GossipOptionId);
    if (!npcEntry || bot->IsInCombat())
        return false;
    if (bot->FindNearestCreature(uint32(own->ObjectID), BOT_CREATURE_SEARCH_RANGE, true))
        return false;
    Creature* const npc = bot->FindNearestCreature(npcEntry, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !bot->InSamePhase(npc))
        return false;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (!npc->IsGossip() || (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_PAID_GOSSIP_RETRY_MS))
        return true;                                        // the talk is done and the creature is on its way
    if (!state.PaidGossipAttempts)
    {
        // Who has no part in the talk may have none in the kill, so the first pick waits for those still on their way.
        if (!state.SummonTalkSinceMs)
            state.SummonTalkSinceMs = now | 1u;
        if (Group const* const group = bot->GetGroup(); group && getMSTimeDiff(state.SummonTalkSinceMs, now) < GROUP_WAIT_MS)
            for (GroupReference const& ref : group->GetMembers())
                if (Player const* const member = ref.GetSource(); member != bot && member->IsInMap(bot) && member->IsAlive()
                    && member->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                    && member->GetDistance(npc) > GROUP_NEAR_YD && member->GetDistance(npc) < GROUP_COMING_YD)
                    return true;
    }

    // The talk starts a fight: the bot recovers first.
    if (GoalRest(bot, BOT_EVENT_TALK_HEALTH_PCT))
        return true;

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    state.LastPaidGossipMs = now;
    GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
    std::vector<GossipMenuItem> const items(menu.GetMenuItems().begin(), menu.GetMenuItems().end());
    int32 const menuId = int32(menu.GetMenuId());
    if (items.empty())
    {
        CollectSummonCostAgain(bot, state, step, npcEntry, uint32(own->ObjectID));
        return true;
    }
    // The option the row names. Without one, the first option first, the smallest part a player can take in it, for as
    // long as the group's last member needs to take his; any of them after that.
    GossipMenuItem const* const named = FindStepGossipOption(bot, step);
    GossipMenuItem const pick = named ? *named : state.PaidGossipAttempts >= SMALL_PARTS ? Trinity::Containers::SelectRandomContainerElement(items) : items.front();
    ++state.PaidGossipAttempts;
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, "picked").Str("kind", "summon_talk")
        .UInt("creature", uint32(own->ObjectID)).UInt("menu", uint32(menuId)).UInt("option", pick.OrderIndex).Str("option_text", pick.OptionText).Emit();
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick.GossipOptionID;
    select.GossipID = menuId;
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    return true;
}

Creature* BotQuestMgr::FindPointGossipNpc(Player* bot, State& state, BotGuideStep const& step)
{
    // The creature already found for this step entry is kept while the bot walks to it, off the point.
    if (!state.PointGossipNpc.IsEmpty())
        return ObjectAccessor::GetCreature(*bot, state.PointGossipNpc);

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        || (!WithinStepArriveRadius(bot, step, x, y, z) && (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE || BotTravelMgr::InAir(bot))))
        return nullptr;

    constexpr float POINT_NPC_RANGE = 30.0f;
    std::list<Creature*> creatures;
    bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * POINT_NPC_RANGE, FindCreatureOptions());
    Creature* npc = nullptr;
    for (Creature* creature : creatures)
        if (creature->IsAlive() && creature->IsGossip() && bot->InSamePhase(creature) && !bot->IsValidAttackTarget(creature)
            && !creature->IsInCombat() && !creature->IsInEvadeMode() && creature->GetExactDist2d(x, y) <= POINT_NPC_RANGE
            && CreatureOffersStepOption(bot, creature, step) && (!npc || bot->GetDistance(creature) < bot->GetDistance(npc))
            && WalkableObjective(bot, state, creature))
            npc = creature;
    if (npc)
        state.PointGossipNpc = npc->GetGUID();
    return npc;
}

bool BotQuestMgr::CollectSummonCostAgain(Player* bot, State& state, BotGuideStep const& step, uint32 npcEntry, uint32 creature)
{
    constexpr uint32 MAX_ROUNDS = 5;
    if (!state.Route)
        return false;
    for (auto const& [itemId, fewest] : GossipItemCosts(npcEntry))
    {
        if (bot->HasItemCount(itemId, fewest))
            continue;
        uint32 row = state.Step;
        while (row > 0)
        {
            BotGuideStep const& candidate = state.Route->Steps[--row];
            if (candidate.QuestId != step.QuestId || candidate.ItemId != itemId || !IsCollectSourceItemStep(candidate))
                continue;
            if (state.SummonCostRoute != state.Route || state.SummonCostTalkRow != state.Step)
            {
                state.SummonCostRoute = state.Route;
                state.SummonCostTalkRow = state.Step;
                state.SummonCostRounds = 0;
            }
            uint32 const from = state.Step;
            uint32 const held = bot->GetItemCount(itemId);
            if (state.SummonCostRounds >= MAX_ROUNDS)
            {
                GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "summon_cost_cap").UInt("to_step", row)
                    .UInt("quest", step.QuestId).UInt("rewinds", state.SummonCostRounds).Emit();
                return false;
            }
            ++state.SummonCostRounds;
            state.SummonCostRow = row;
            MoveCursorBack(state, row);
            GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "summon_cost").UInt("to_step", row)
                .UInt("from_step", from).UInt("quest", step.QuestId).UInt("npc", npcEntry).UInt("creature", creature).UInt("item", itemId)
                .UInt("held", held).UInt("needed", SourceItemCollectCount(state.Route->Steps[row])).UInt("rewinds", state.SummonCostRounds).Emit();
            return true;
        }
    }
    return false;
}

bool BotQuestMgr::IsCollectingSummonCost(Player* bot, State const& state)
{
    if (!state.Route || state.SummonCostRoute != state.Route || state.SummonCostRow != state.Step || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[state.Step];
    return bot->GetQuestStatus(row.QuestId) == QUEST_STATUS_INCOMPLETE && !bot->HasItemCount(row.ItemId, SourceItemCollectCount(row), true);
}

bool BotQuestMgr::PickTalkStepGossipOption(Player* bot, State& state, BotGuideStep const& step)
{
    // A quest-less row only: a quest's row picks its option through CreditNpcGossipObjective, and a re-pick here each
    // retry would restart whatever the option starts (an escort, a scripted event) until the attempt cap.
    if (!bot || step.QuestId || !StepNamesGossipOption(step))
        return false;
    // An objective row naming no creature or object takes the option from a creature standing at its point.
    bool const atPointRow = !step.NpcId;
    if (atPointRow && (step.Action != BotGuideAction::Objective || step.GameObjectId))
        return false;
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    Creature* npc = atPointRow ? FindPointGossipNpc(bot, state, step)
        : bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !npc->IsAlive() || !bot->InSamePhase(npc) || IsForFighting(bot, npc) || !npc->IsGossip())
    {
        // The creature found at the point is lost: the row advances from where the bot stands, not walks back.
        if (atPointRow && !state.PointGossipNpc.IsEmpty())
        {
            Advance(bot, state);
            return true;
        }
        return false;
    }
    uint32 const npcEntry = npc->GetEntry();

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick the step's gossip option", "step gossip option " + std::to_string(step.GossipOptionId)
            + " / '" + step.GossipOptionText + "'");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // The client's sequence: CMSG_TALK_TO_GOSSIP, then the option of the menu the server sent this bot (its conditions
    // decide what is offered: 123176 only with 79573 rewarded).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    char const* pickedBy = "gossip_option_id";
    GossipMenuItem const* item = FindStepGossipOption(bot, step, &pickedBy);
    if (!item)
    {
        std::string offered;
        for (GossipMenuItem const& option : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            offered += (offered.empty() ? "" : ",") + std::to_string(option.GossipOptionID);
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, "not_offered").Str("kind", "step_option")
            .Int("gossip_option_id", step.GossipOptionId).UInt("menu", menuId).Str("offered", offered).Emit();
        bot->PlayerTalkClass->SendCloseGossip();
        if (atPointRow)
        {
            Advance(bot, state);
            return true;
        }
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const optionId = item->GossipOptionID;
    std::string const optionText = item->OptionText;
    uint32 const trainerId = item->OptionNpc == GossipOptionNpc::Trainer
        ? sObjectMgr->GetCreatureTrainerForGossipOption(npcEntry, menuId, item->OrderIndex) : 0;
    uint32 const mapBefore = bot->GetMapId();

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npcEntry;

    InteractEv("gossip", bot, state, npcEntry, npc->GetGUID(), step.QuestId, "picked").Str("kind", "step_option")
        .Str("picked_by", pickedBy).Int("gossip_option_id", optionId).UInt("menu", menuId).Str("option_text", optionText)
        .UInt("map", mapBefore).Bool("teleporting", bot->IsBeingTeleported())
        .Emit();
    if (trainerId)
        LearnFreeTrainerSpells(bot, npc, trainerId);

    Advance(bot, state);

    // What the option did is done before the teleport it started lands: the intro skip rewards the Dalaran
    // introduction's quests, so the rows that serve them are passed here, in full, rather than read as a step on
    // their map (2731) that the landing would arm a trip to before the tick's bounded skip pass reaches them.
    uint32 skipped = 0;
    for (uint32 round = 0; round < 16; ++round)
    {
        uint32 const n = SkipSatisfiedSteps(bot, state, 64);
        skipped += n;
        if (!n)
            break;
    }
    if (skipped && state.Route)
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key).UInt("n", skipped)
            .UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("after", "step_gossip_option").Emit();
    return true;
}

bool BotQuestMgr::ChooseChromieTimeline(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId)
        return false;

    int32 const record = sBotMgr->GetChromieTimePolicyExpansion();
    if (!record)
    {
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: Bot.ChromieTime.Expansion is off, no timeline to pick");
        return false;
    }
    // Already in a timeline: the step's jumps dispatch on it.
    if (bot->m_activePlayerData->UiChromieTimeExpansionID != 0)
        return false;
    // Out of attempts with no timeline: none of the step's jumps can fire and the guide's next section is another
    // timeline's, so the bot stops here rather than walking on.
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        FailStep(bot, state, 0, STOP_CHROMIE_TIME_CHOICE, "Chromie (" + std::to_string(step.NpcId) + ") did not take the "
            + std::to_string(record) + " timeline selection after " + std::to_string(state.PaidGossipAttempts) + " attempt(s)");
        return true;
    }

    Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !bot->InSamePhase(npc))
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "Chromie Time choice: walking to the step point of NPC " + std::to_string(step.NpcId));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: no live NPC " + std::to_string(step.NpcId) + " in range of the step point");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry()) + ")");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    // The client's sequence: open the gossip (CMSG_TALK_TO_GOSSIP), pick "Select a timeline" from the menu the bot was
    // offered (CMSG_GOSSIP_SELECT_OPTION: Player::OnGossipSelect opens the ChromieTime interaction for a ChromieTimeNpc
    // option), then answer the picker with the timeline (CMSG_CHROMIE_TIME_SELECT_EXPANSION's validation and calls).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* item = FindStepGossipOption(bot, step);
    if (!item || item->OptionNpc != GossipOptionNpc::ChromieTimeNpc)
    {
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), 0, "no_option").Str("kind", "chromie_time")
            .Int("gossip_option_id", step.GossipOptionId).UInt("menu", menuId)
            .UInt("options", bot->PlayerTalkClass->GetGossipMenu().GetMenuItemCount()).Emit();
        bot->PlayerTalkClass->SendCloseGossip();
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap
    }

    int32 const optionId = item->GossipOptionID;
    std::string const optionText = item->OptionText;
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), 0, "picked").Str("kind", "chromie_time")
        .Int("gossip_option_id", optionId).UInt("menu", menuId).Str("option_text", optionText).Emit();

    ChromieTimeSelectResult const result = bot->SelectChromieTimeExpansion(npc->GetGUID(), record);
    UIChromieTimeExpansionInfoEntry const* entry = sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(record));
    BotEvent("Guide", "selection", "chromie").Bot(bot).Str("what", result == ChromieTimeSelectResult::Ok ? "chosen" : "choice_refused")
        .Int("record", record).Str("era", entry ? Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)) : "")
        .Str("result", Player::GetChromieTimeSelectResultName(result)).UInt("npc", npc->GetEntry()).UInt("level", uint32(bot->GetLevel()))
        .Int("timeline", int32(bot->m_activePlayerData->UiChromieTimeExpansionID)).Emit();
    bot->PlayerTalkClass->SendCloseGossip();

    if (result != ChromieTimeSelectResult::Ok)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    Advance(bot, state);
    return true;
}

bool BotQuestMgr::ReenterQuestGossip(Player* bot, State& state, uint32 questId)
{
    // Not gated on combat: the step action runs only on a tick the target layer yields, and a bot left in combat by an
    // attacker it is not fighting (a Scarlet Infantryman by the Havenshire stable) walks on, as a player does.
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || bot->GetVehicle())
        return false;

    if (state.QuestGossipRoute != state.Route || state.QuestGossipStep != state.Step || state.QuestGossipAttempt != state.EvAttemptId)
    {
        state.QuestGossipRoute = state.Route;
        state.QuestGossipStep = state.Step;
        state.QuestGossipAttempt = state.EvAttemptId;
        state.QuestGossipDone = false;
        state.QuestGossipEntry = 0;
    }
    if (state.QuestGossipDone)
        return false;

    uint32 const now = getMSTime();
    auto finish = [&](char const* result, ObjectGuid guid = ObjectGuid::Empty)
    {
        state.QuestGossipDone = true;
        InteractEv("quest_gossip", bot, state, state.QuestGossipEntry, guid, questId, result)
            .UInt("menu", state.QuestGossipMenu).UInt("option", state.QuestGossipOption)
            .UInt("walk_ms", state.QuestGossipStartMs ? getMSTimeDiff(state.QuestGossipStartMs, now) : 0).Emit();
        return false;
    };

    if (!state.QuestGossipEntry)
    {
        // The quest's own NPCs: its enders, then its starters.
        std::vector<uint32> entries;
        for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
            entries.push_back(entry);
        for (auto const& [entry, quest] : *sObjectMgr->GetCreatureQuestRelationMapHACK())
            if (quest == questId && std::find(entries.begin(), entries.end(), entry) == entries.end())
                entries.push_back(entry);

        // An option of theirs that their SmartAI acts on, whose conditions name the quest and that the bot meets.
        std::unordered_map<uint32, std::pair<uint32, uint32>> options;   // entry -> (menu, option)
        for (uint32 entry : entries)
        {
            CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(entry);
            if (!tmpl || tmpl->AIName != "SmartAI")
                continue;
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
            {
                if (holder.event.type != SMART_EVENT_GOSSIP_SELECT || !holder.event.gossip.sender)
                    continue;
                uint32 const menu = holder.event.gossip.sender, option = holder.event.gossip.action;
                if (!sConditionMgr->GossipMenuOptionConditionsNameQuest(menu, option, questId))
                    continue;
                for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menu))
                    if (item.OrderIndex == option && item.Conditions.Meets(bot))
                    {
                        options.try_emplace(entry, menu, option);
                        break;
                    }
            }
        }
        if (options.empty())
        {
            state.QuestGossipDone = true;   // the quest has no such option: nothing to log
            return false;
        }

        // The nearest spawn of one of them on the bot's map, in a phase the bot is in.
        BotPerf::Scope const perfPick(BotPerf::Id::QuestGossipReenter);
        float bestDist = -1.0f;
        for (auto const& [entry, opt] : options)
            for (BotCreatureSpawnPoint const& point : GetCreatureSpawnPoints(entry))
            {
                if (point.Map != bot->GetMapId())
                    continue;
                CreatureData const* const data = sObjectMgr->GetCreatureData(point.SpawnId);
                if (!data || !PhasingHandler::InDbPhaseShift(bot, data->phaseUseFlags, data->phaseId, data->phaseGroup))
                    continue;
                float const dist = bot->GetExactDist(data->spawnPoint);
                if (bestDist < 0.0f || dist < bestDist)
                {
                    bestDist = dist;
                    state.QuestGossipEntry = data->id;
                    state.QuestGossipMenu = opt.first;
                    state.QuestGossipOption = opt.second;
                    data->spawnPoint.GetPosition(state.QuestGossipX, state.QuestGossipY, state.QuestGossipZ);
                }
            }
        state.QuestGossipStartMs = now;
        if (!state.QuestGossipEntry)
        {
            state.QuestGossipEntry = options.begin()->first;
            state.QuestGossipMenu = options.begin()->second.first;
            state.QuestGossipOption = options.begin()->second.second;
            return finish("no_spawn_in_phase");
        }
        InteractEv("quest_gossip", bot, state, state.QuestGossipEntry, ObjectGuid::Empty, questId, "walking")
            .UInt("menu", state.QuestGossipMenu).UInt("option", state.QuestGossipOption).Real("spawn_yd", bestDist).Emit();
    }

    constexpr uint32 BOT_QUEST_GOSSIP_WALK_MS = 180000;
    // The walk is a way in among hostiles, as the approach block plays one: out of a fight it starts and goes on rested to
    // 95% (a Wave B bot relogged at 25% after its Dark Rider fights died to a Scarlet Medic on the walk to Salanar). The
    // rest is not charged to the walk's clock.
    constexpr uint8 BOT_QUEST_GOSSIP_REST_PCT = 95;
    if (!bot->IsInCombat() && bot->GetHealthPct() < float(BOT_QUEST_GOSSIP_REST_PCT)
        && RestInPlace(bot, state, BOT_QUEST_GOSSIP_REST_PCT, false))
    {
        state.QuestGossipStartMs += std::min<uint32>(getMSTimeDiff(state.QuestGossipStartMs, now), 250);
        RefreshStepBudget(state, now);
        return true;
    }
    Creature* npc = bot->FindNearestCreature(state.QuestGossipEntry, 40.0f);
    if (npc && !bot->CanSeeOrDetect(npc))
        npc = nullptr;
    if (!npc || bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        if (getMSTimeDiff(state.QuestGossipStartMs, now) > BOT_QUEST_GOSSIP_WALK_MS)
            return finish("walk_timeout");
        if (npc)
            WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        else if (bot->GetExactDist2d(state.QuestGossipX, state.QuestGossipY) > BOT_INTERACT_RANGE)
            WalkToTarget(bot, state, state.QuestGossipX, state.QuestGossipY, state.QuestGossipZ);
        else
            return finish("npc_not_found");
        RefreshStepBudget(state, now);
        return true;
    }

    // Open the gossip the way a client does and pick the option, if the menu offers it.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    uint32 const shownMenu = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* pick = nullptr;
    if (shownMenu == state.QuestGossipMenu)
        for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            if (item.OrderIndex == state.QuestGossipOption)
                pick = &item;
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        return finish("not_offered", npc->GetGUID());
    }

    size_t const phasesBefore = bot->GetPhaseShift().GetPhases().size();
    auto const phaseAuras = [bot]
    {
        Unit::AuraEffectList const& effects = bot->GetAuraEffectsByType(SPELL_AURA_PHASE);
        return uint32(std::distance(effects.begin(), effects.end()));
    };
    uint32 const phaseAurasBefore = phaseAuras();
    std::string const pickText = pick->OptionText;
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(shownMenu);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npc->GetEntry();

    state.QuestGossipDone = true;
    state.RideNoneStep = UINT32_MAX;     // the step's next search is logged afresh
    state.RidePick.Clear();              // the vehicle walked to before is picked afresh among what the bot now sees
    state.HasMoveTarget = false;
    InteractEv("quest_gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, "selected")
        .UInt("menu", shownMenu).UInt("option", state.QuestGossipOption).Str("option_text", pickText)
        .UInt("phases_from", uint32(phasesBefore)).UInt("phases_to", uint32(bot->GetPhaseShift().GetPhases().size()))
        .UInt("phase_auras_from", phaseAurasBefore).UInt("phase_auras_to", phaseAuras())
        .UInt("walk_ms", getMSTimeDiff(state.QuestGossipStartMs, now)).Emit();
    RefreshStepBudget(state, now);
    return true;
}
