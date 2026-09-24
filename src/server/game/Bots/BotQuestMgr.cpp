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

#include "BotQuestMgr.h"
#include "BotGuideMgr.h"
#include "BotLootMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "Creature.h"
#include "DynamicObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    // How often the controller runs its logic. Player::Update() ticks much more
    // often; the search/DB work is throttled to this interval.
    constexpr uint32 ACTION_INTERVAL_MS = 250;

    // Stop this close to an NPC before interacting. Must stay below
    // INTERACTION_DISTANCE (5.0) so the core accepts the interaction.
    constexpr float BOT_INTERACT_RANGE = 4.0f;

    // Stop this close to a kill target before it counts as "in melee range".
    constexpr float BOT_KILL_RANGE = 3.0f;

    // How far to look for a quest NPC / objective creature before walking to
    constexpr float BOT_CREATURE_SEARCH_RANGE = 120.0f;

    // Consider a movement step complete this close to its destination.
    constexpr float BOT_ARRIVE_RANGE = 3.0f;

    // Per-step watchdog: abandon a step that has not advanced in this long.
    constexpr uint32 STEP_TIMEOUT_MS = 30000;
    constexpr uint32 KILL_STEP_TIMEOUT_MS = 240000;

    // --- Ground-effect avoidance (patch 0012) -----------------------------

    char const* ActionName(BotGuideAction action)
    {
        switch (action)
        {
            case BotGuideAction::Goto:      return "goto";
            case BotGuideAction::Accept:    return "accept";
            case BotGuideAction::TurnIn:    return "turnin";
            case BotGuideAction::Kill:      return "kill";
            case BotGuideAction::Mob:       return "mob";
            case BotGuideAction::Collect:   return "collect";
            case BotGuideAction::Complete:  return "complete";
            case BotGuideAction::Objective: return "objective";
            case BotGuideAction::Target:    return "target";
            case BotGuideAction::Talk:      return "talk";
            case BotGuideAction::Use:       return "use";
            case BotGuideAction::Cast:      return "cast";
            case BotGuideAction::Zone:      return "zone";
            default:                        return "other";
        }
    }
}

BotQuestMgr* BotQuestMgr::instance()
{
    static BotQuestMgr instance;
    return &instance;
}

void BotQuestMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    if (!bot || !bot->IsInWorld())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Enabled", true))
        return;

    uint32 const now = getMSTime();
    State& state = _states[bot->GetGUID()];

    if (!bot->IsAlive())
        return;


    if (state.Finished || !state.Route)
        return;

    if (state.LastRunMs && now - state.LastRunMs < ACTION_INTERVAL_MS)
        return;
    state.LastRunMs = now;

    if (state.Step >= state.Route->Steps.size())
    {
        state.Finished = true;
        StopCombat(bot, state);
        TC_LOG_INFO("bots", "Bot '{}' finished guide route '{}'", bot->GetName(), state.Route->Key);
        return;
    }

    BotGuideStep const& step = state.Route->Steps[state.Step];

    // Watchdog: a step that cannot be executed (unsupported objective, missing
    // NPC, client scene, ...) must not stall the whole route. This is checked
    // *before* hazard avoidance: resting the step budget on every hazard would
    // otherwise let a bot that re-enters an effect reset its own watchdog and
    // never advance (the Northshire Vineyards fire is exactly such a trap).
        return;
    }

    // A step that repeatedly drives the bot into a ground hazard is not going
    // to complete; skip it rather than oscillating forever.
    if (state.HazardAvoidCount >= 5)
    {
        TC_LOG_INFO("bots", "Bot '{}' step {} ({}) kept entering a ground hazard, skipping",
            bot->GetName(), state.Step, ActionName(step.Action));
        Advance(bot, state);
        return;
    }

    // Ground hazards (standing fires, etc.) take precedence over the current
    // step: walk out of the effect before trying to do anything else.
    if (AvoidHazards(bot, state))
        return;

    switch (step.Action)
    {
        case BotGuideAction::Goto:                                 DoGoto(bot, state, step); break;
        case BotGuideAction::Accept:                               DoAccept(bot, state, step); break;
        case BotGuideAction::TurnIn:                               DoTurnIn(bot, state, step); break;
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:                                  DoKill(bot, state, step); break;
        case BotGuideAction::Collect:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete:                             DoHint(bot, state, step); break;
        case BotGuideAction::Target:
        case BotGuideAction::Talk:
            if (step.NpcId)
                state.LastInteractNpcId = step.NpcId;
            Advance(bot, state);
            break;
        default:
            Advance(bot, state);
            break;
    }
}

void BotQuestMgr::StopBot(ObjectGuid guid)
{
    _states.erase(guid);
}

void BotQuestMgr::OnBotResurrected(Player* bot)
{
    if (!bot)
        return;

    auto itr = _states.find(bot->GetGUID());
    if (itr == _states.end())
        return;

}

{
    if (!bot)
        return {};

    auto itr = _states.find(bot->GetGUID());
    if (itr == _states.end() || !itr->second.Route)
        return {};
}

void BotQuestMgr::Advance(Player* bot, State& state)
{
    ++state.Step;
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;

    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
}

void BotQuestMgr::MoveTo(Player* bot, State& state, float x, float y, float z)
{
        return;

    // Don't reset an in-flight path to the same destination every tick.
    if (state.HasMoveTarget
        && std::fabs(state.MoveX - x) < 0.5f
        && std::fabs(state.MoveY - y) < 0.5f
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        return;

    state.HasMoveTarget = true;
    state.MoveX = x;
    state.MoveY = y;
    state.MoveZ = z;
    bot->GetMotionMaster()->MovePoint(0, x, y, z);
}

{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
}

void BotQuestMgr::DoGoto(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        Advance(bot, state);
        return;
    }

    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
    {
        Advance(bot, state);
        return;
    }

    MoveTo(bot, state, x, y, z);
}

void BotQuestMgr::DoAccept(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        Advance(bot, state);
        return;
    }

    {
        Advance(bot, state);
        return;
    }

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest)
    {
        Advance(bot, state);
        return;
    }

    // The compiler flattens the guide's class/race conditionals: a step group
    if (!bot->CanTakeQuest(quest, false))
    {
        Advance(bot, state);
        return;
    }

    uint32 npcId = step.NpcId;
    if (!npcId)
        npcId = state.LastInteractNpcId;
    if (!npcId)
    {
        return;
    }

}

void BotQuestMgr::DoTurnIn(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        Advance(bot, state);
        return;
    }

    QuestStatus const status = bot->GetQuestStatus(step.QuestId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        Advance(bot, state);
        return;
    }

    if (status == QUEST_STATUS_INCOMPLETE)
    {
        return;
    }

    if (!npcId)
        npcId = sBotGuideMgr->GetQuestEnder(step.QuestId);
    {
        return;
    }

}

void BotQuestMgr::DoKill(Player* bot, State& state, BotGuideStep const& step)
{

    if (questId)
    {
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        {
            // Conditional variant that is not on this bot's quest log.
            Advance(bot, state);
            return;
        }

        if (status == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            TC_LOG_INFO("bots", "Bot '{}' completed objectives for quest {}", bot->GetName(), questId);
            Advance(bot, state);
            return;
        }
    }

    {
        Advance(bot, state);
        return;
    }

    Creature* target = nullptr;
    if (!state.AttackTarget.IsEmpty())
        target = ObjectAccessor::GetCreature(*bot, state.AttackTarget);

    if (!target || !target->IsAlive())
    {
        state.AttackTarget = target ? target->GetGUID() : ObjectGuid::Empty;
    }

    if (!target)
    {
        return;
    }

    // Some Zygor `kill` targets are friendly, interaction-only creatures (an
    // objective on a rescue NPC). Credit those instead of attacking.
    if (!bot->IsValidAttackTarget(target))
    {
        if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            Advance(bot, state);
        }
        return;
    }

}

void BotQuestMgr::DoHint(Player* bot, State& state, BotGuideStep const& step)
{
    if (step.QuestId)
    {
        state.CurrentQuest = step.QuestId;

        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED)
        {
            Advance(bot, state);
            return;
        }
    }

    // The objective location is only a hint; the following kill step does the
    // actual work. Some objectives are interaction-based (Zygor emits
    // `objective q,n` right after a `talk`), so credit a matching friendly NPC.
    if (step.QuestId && state.LastInteractNpcId)
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
        {
            bool needsInteraction = false;
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || uint32(objective.ObjectID) != state.LastInteractNpcId)
                    continue;
                if (bot->GetQuestObjectiveData(step.QuestId, objective.ID) < objective.Amount)
                    needsInteraction = true;
            }

            if (needsInteraction)
            {
                Creature* npc = bot->FindNearestCreature(state.LastInteractNpcId, BOT_NPC_SEARCH_RANGE);
                if (npc)
                {
                    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
                    {
                        return;
                    }
                    bot->KilledMonsterCredit(state.LastInteractNpcId, npc->GetGUID());
                    return;
                }
            }
        }
    }

    if (step.HasCoordinate())
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        {
            return;
        }
    }

    Advance(bot, state);
}

void BotQuestMgr::StopCombat(Player* bot, State& state)
{
    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    state.AttackTarget.Clear();
}

bool BotQuestMgr::AvoidHazards(Player* bot, State& state)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true))
        return false;

    {




    // Pick the hazard we are most deeply inside of (smallest distance - radius).

    if (!threat)
    {
        if (state.HazardAvoidActive)
        {
            state.HazardAvoidActive = false;
            state.HazardSource.Clear();
            TC_LOG_INFO("bots", "Bot '{}' is clear of ground hazards", bot->GetName());
        }
        return false;
    }


    float const safeZ = bot->GetPositionZ();

    if (!state.HazardAvoidActive)
    {
        state.HazardAvoidActive = true;
        ++state.HazardAvoidCount;
        TC_LOG_INFO("bots", "Bot '{}' avoiding ground hazard '{}' (radius {:.1f})",

        // Do not run into the effect while chasing: break off for now. The
        // next DoKill tick re-engages once we are clear.
        if (bot->GetVictim())
            bot->AttackStop();
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
    }

    // MoveTo() is a no-op while already pathing to the same spot.
    MoveTo(bot, state, safeX, safeY, safeZ);
    return true;
}
