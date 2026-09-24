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

#include "BotAI.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "Config.h"
#include "Group.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "Player.h"

namespace
{
    constexpr float BOT_FOLLOW_ANGLE = float(M_PI);
}

BotAI::BotAI(Player* player) : PlayerAI(player)
{
}

void BotAI::UpdateAI(uint32 diff)
{
    if (!me->IsInWorld())
    {
        StopFollow();
        return;
    }

    // The bot's overarching goal dictates what it does:
    //   * None / no controller yet (raiding/dungeoning/pvping) -> idle.
    BotGoal const goal = sBotMgr->GetBotGoal(me);
    {
        return;
    }

    if (!me->IsAlive())
    {
        StopFollow();
        return;
    }

    {
        StopFollow();
        return;
    }


    {
        StopFollow();
    }

    bool const following = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;
}

void BotAI::StartFollow(Unit* target)
{
    _followTarget = target->GetGUID();
    _following = true;

    float const distance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);

    TC_LOG_DEBUG("bots", "BotAI: '{}' starts following '{}' (distance {})",
        me->GetName(), target->GetName(), distance);

}

void BotAI::StopFollow()
{
    if (!_following && _followTarget.IsEmpty())
        return;

    _following = false;
    _followTarget.Clear();

    if (me->HasUnitState(UNIT_STATE_FOLLOW))
    {
        TC_LOG_DEBUG("bots", "BotAI: '{}' stops following", me->GetName());
        me->GetMotionMaster()->Remove(FOLLOW_MOTION_TYPE);
        me->StopMoving();
    }
}
