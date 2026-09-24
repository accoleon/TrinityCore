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
#include "Config.h"
#include "Creature.h"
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
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"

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


}

BotQuestMgr* BotQuestMgr::instance()
{
    static BotQuestMgr instance;
    return &instance;
}

void BotQuestMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Enabled", true))
        return;

    uint32 const now = getMSTime();
    State& state = _states[bot->GetGUID()];


        return;

    if (state.LastRunMs && now - state.LastRunMs < ACTION_INTERVAL_MS)
        return;
    state.LastRunMs = now;

    {
        state.Finished = true;
        StopCombat(bot, state);
        return;
    }
    }
}

void BotQuestMgr::StopBot(ObjectGuid guid)
{
    _states.erase(guid);
}

{
    if (!bot)

    auto itr = _states.find(bot->GetGUID());
}

void BotQuestMgr::Advance(Player* bot, State& state)
{
    ++state.Step;
    state.AttackTarget.Clear();

    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
}

{
        return;

    bot->GetMotionMaster()->MovePoint(0, x, y, z);
}

{
    {
        Advance(bot, state);
        return;
    }

}

{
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

}

void BotQuestMgr::StopCombat(Player* bot, State& state)
{
    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    state.AttackTarget.Clear();
}
