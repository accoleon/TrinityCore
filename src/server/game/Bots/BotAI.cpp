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
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
#include "BotGearMgr.h"
#include "BotTravelMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "Config.h"
#include "Group.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Timer.h"

namespace
{
    constexpr float BOT_FOLLOW_ANGLE = float(M_PI);

    // How long a bot stays dead before it is resurrected. Short, because a bot
    // has nobody to run back to its corpse; it simply comes back and resumes.
    constexpr uint32 BOT_CORPSE_RECOVERY_DELAY_MS = 4000;

    /// Whether a player is a *real* player rather than another bot. Bot sessions
    /// are flagged at login (`BotMgr::LoginBot`), and that one flag is what the
    /// whole framework - including `BotLfgMgr`'s human side - tests for, so a
    /// session that is not flagged is a person's. That includes the socket-pair
    /// session the human-side test harness stands up (AGENTS.md, "Testing a
    /// human-side path without a client").
    bool IsRealPlayer(Player* player)
    {
        return player && player->GetSession() && !player->GetSession()->IsBotSession();
    }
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

    // Corpse recovery is goal-independent: a dead/ghost bot must come back
    // before any other behaviour can run. Without this a bot that dies while
    // idling (e.g. under the leveling goal with no leader) would stay a ghost
    // forever.
    if (HandleCorpseRecovery(diff))
    {
        StopFollow();
        return;
    }

    // Keep the bot's equipment repaired. Bots have no vendor to visit, so this
    // is a simulated free repair; without it a weapon eventually breaks and the
    // bot silently stops being able to use weapon abilities (Slam returns
    // SPELL_FAILED_EQUIPPED_ITEM_CLASS for a broken weapon).
    uint32 const now = getMSTime();
    if (now >= _nextRepairCheckMs)
    {
        _nextRepairCheckMs = now + 15000;
        sBotLootMgr->RepairEquipment(me);
    }

    // A bot levels *inside a timeline* (roadmap item 12): the pool enters one for a bot
    // that is old enough for it, because a bot has no client to pick it from Chromie's
    // gossip menu and the guide routes' zones are the timeline's content. A bot that
    // already has a timeline keeps it, so an explicit `.bots chromietime` decision is not
    // fought over.
    if (now >= _nextChromieTimeCheckMs)
    {
        _nextChromieTimeCheckMs = now + 10000;
        sBotMgr->EnsureChromieTime(me);
    }


    // Autogearing is a general layer too: whatever the goal, wear looted
    // upgrades (the throttled scan is the catch-all after login, level-up and
    // a loot).
    sBotGearMgr->UpdateBot(me, diff);

    // Selling what the advisor does not wear (roadmap item 43). Without this the
    // bags silt up with duplicate and never-worn gear until a quest item no longer
    // fits - which blocks the whole ITEM-objective path (`CanStoreNewItem` has no
    // quest-item exception). The loot path sells under bag pressure; this is the
    // steady drip in between, and it runs *after* the gear pass so anything the
    // advisor wants is already worn.
    uint32 const sweepSeconds = uint32(sConfigMgr->GetIntDefault("Bot.AutoSell.Interval", 60));
    if (sweepSeconds && now >= _nextSurplusSweepMs)
    {
        _nextSurplusSweepMs = now + sweepSeconds * 1000;
        sBotLootMgr->SellSurplus(me);
    }

    // And so is riding: a level-10 character's client teaches Apprentice Riding
    // and every account owns a ground mount, but a bot has neither a trainer nor
    // a mount journal (roadmap item 5's mount slice). Idempotent and cheap, and
    // this catch-all also covers login and a level-up.
    sBotTravelMgr->EnsureMountAbility(me);

    // The Dungeon Finder layer (roadmap item 49). It comes before the goal
    // dispatch because the finder handshakes are not goal-specific: a bot with a
    // join proposal waiting must answer it (a socket-less bot receives no
    // SMSG_LFG_PROPOSAL), and a bot the manager keeps queued must be re-queued
    // after the queue drops it - whatever the goal is doing otherwise.
    sBotLfgMgr->UpdateBot(me, diff);

    // The bot's overarching goal dictates what it does:
    //   * Questing  -> BotQuestMgr walks a quest route;
    //   * Leveling  -> follow the party's real player (below);
    //   * None / no controller yet (raiding/dungeoning/pvping) -> idle.
    //
    // One state overrides the goal: the bot stands inside an instance that its
    // own guide route does not belong to (the Dungeon Finder put it there,
    // roadmap item 49). The quest controller freezes the route and *says so* -
    // this is the same predicate it guards its own step execution with, so a
    // bot is never held by one side and questing by the other - and the bot
    // behaves as a party member instead, whatever its goal is.
    BotGoal const goal = sBotMgr->GetBotGoal(me);
    bool const inInstance = sBotQuestMgr->HoldsRouteInInstance(me);
    if (!inInstance)
        _instancePartyState = -1;

    if (goal == BotGoal::Questing || inInstance)
    {
        if (goal == BotGoal::Questing)
            // A no-op while the route is held (the manager returns before it can
            // move the bot, skip a step or write the cursor).
            sBotQuestMgr->UpdateBot(me, diff);

        if (inInstance)
            UpdateInstanceParty();
        else
            StopFollow();

        return;
    }

    if (!me->IsAlive())
    {
        StopFollow();
        return;
    }

    if (goal != BotGoal::Leveling)
    {
        StopFollow();
        return;
    }

    FollowPartyAnchor();
}

{
    if (!sConfigMgr->GetBoolDefault("Bot.Follow.Enabled", true))
        return nullptr;

    Player* const anchor = ResolveFollowTarget();
    if (!anchor || anchor->GetMap() != me->GetMap())
    {
        StopFollow();
        return nullptr;
    }

    bool const following = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;
        StartFollow(anchor);

    return anchor;
}

Player* BotAI::ResolveFollowTarget()
{
    Group* group = me->GetGroup();
    if (!group)
        return nullptr;

    ObjectGuid const leaderGuid = group->GetLeaderGUID();

    // The group's leader is the party's anchor whenever it is a real player: the
    // open-world `.bots goal <bot> leveling` setup and a dungeon party whose human
    // claimed the leader crown both walk behind that one person.
    if (leaderGuid != me->GetGUID())
        if (Player* leader = ObjectAccessor::FindConnectedPlayer(leaderGuid))
            if (IsRealPlayer(leader))
                return leader;

    // A *bot* wears the group's crown when nobody claimed it: `LFGQueue`'s
    // proposal picks its leader among the queue entries that carry
    // `PLAYER_ROLE_LEADER`, the fill's bots are the ones that do, and a real
    // client queues without the bit - so a filled party is led by a bot. The crown
    // is a bookkeeping fact, not a person to walk behind: a bot leader holds its
    // own position (`BotQuestMgr::HoldsRouteInInstance` freezes the route, and
    // this layer has nothing else to do), so every bot that chains onto it stands
    // still with it - the whole party inert and the human it was filled for
    // alone, which is the live Wailing Caverns run. Walk behind the party's real
    // player instead; the leader bot asks the same question and gets the same
    // answer, so it moves as well.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && IsRealPlayer(member))
                return member;

    // No real player in the party at all (an all-bot dungeon party): its own
    if (leaderGuid != me->GetGUID())
        return ObjectAccessor::FindConnectedPlayer(leaderGuid);

    return nullptr;
}

void BotAI::UpdateInstanceParty()
{
    // Who the bot follows is exactly the `Leveling` path's rule, so it is the

    // *first* tick in an instance must log the state as it is, including "no
    // member to follow" - an all-bot party has no human to walk behind, and that
    // is exactly the case a log has to name.
    if (_instancePartyState != partyState)
    {
        _instancePartyState = partyState;

        {
            Group* group = me->GetGroup();
            char const* relation = (group && group->GetLeaderGUID() == anchor->GetGUID())
                ? "the group leader" : "the party's real player";
            TC_LOG_INFO("bots", "Bot '{}' is inside instance map {}; following '{}' ({}; guide route held)",
                me->GetName(), me->GetMapId(), anchor->GetName(), relation);
        }
        else
        {
            Group* group = me->GetGroup();
            char const* why = !group ? "it is not grouped"
                : (group->IsLeader(me->GetGUID()) ? "it leads the group itself and the party holds no real player"
                                                  : "its group has no real player on this map");
            TC_LOG_INFO("bots", "Bot '{}' is inside instance map {} with nobody to follow ({}); holding position, its guide route stays frozen",
                me->GetName(), me->GetMapId(), why);
        }
    }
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

bool BotAI::HandleCorpseRecovery(uint32 /*diff*/)
{
    if (me->IsAlive() && !me->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        _corpseRecoveryStartMs = 0;
        return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.CorpseRecovery.Enabled", true))
        return true;

    if (!_corpseRecoveryStartMs)
    {
        _corpseRecoveryStartMs = now;
        TC_LOG_INFO("bots", "Bot '{}' is dead or a ghost; recovering in {} ms",
            me->GetName(), BOT_CORPSE_RECOVERY_DELAY_MS);
    }

    if (now - _corpseRecoveryStartMs < BOT_CORPSE_RECOVERY_DELAY_MS)
        return true;

    // Come back at full health, clear the corpse and the ghost flag, drop
    // combat and reset movement so the next behaviour tick starts clean.
    me->CombatStop(true);
    me->ResurrectPlayer(1.0f);
    me->SpawnCorpseBones();
    me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->GetMotionMaster()->Clear();


    _corpseRecoveryStartMs = 0;
    sBotLootMgr->RepairEquipment(me);
    sBotQuestMgr->OnBotResurrected(me);
    return false;
}
