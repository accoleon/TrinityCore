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

#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Timer.h"
#include <algorithm>

namespace
{
    /// How long `QueueParty` waits between two attempts. Long enough that a
    /// refused join is not retried every tick (the LFG gates it hit - level,
    /// gear, timeline, a missing areatrigger - do not change in a second), short
    /// enough that a scripted test sees the party fill within a few seconds.
    constexpr uint32 BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS = 5000;

    /// How long a bot the finder refused is kept out of the candidate pool. The
    /// gates that refuse a join (level, gear score, timeline, a missing areatrigger
    /// or lock row) are per character and do not change in seconds, so retrying
    /// sooner only floods the log; the backoff also lets the party seat a
    /// replacement instead of stalling on a member that can never queue.
    constexpr uint32 BOT_LFG_REFUSED_BACKOFF_MS = 60 * 1000;

    /// The composition a 5-man dungeon needs (`LFG_TANKS_NEEDED` /
    /// `LFG_HEALERS_NEEDED`); the remaining party slots are damage.
    constexpr uint32 BOT_LFG_TANKS = lfg::LFG_TANKS_NEEDED;
    constexpr uint32 BOT_LFG_HEALERS = lfg::LFG_HEALERS_NEEDED;

    /// The roles this bot's *class* can declare before the finder's own filter.
    ///
    /// This mirrors `LFGMgr::FilterClassRoles` exactly, and that mirror is the
    /// point: the filter derives the allowed roles from the class's
    /// specializations (`ChrSpecialization.db2`), **not** from the bot's active
    /// specialization, and masks a join's declared roles with them. So a hybrid
    /// class may declare tank or healer while specced damage, and a pure damage
    /// class (rogue, mage) genuinely cannot - its declared role would be masked
    /// away and `LFGMgr::JoinLfg` would return without queueing anything.
    uint8 AllowedLfgRoles(Player const* bot)
    {
    }

    char const* LfgStateNameText(uint8 state)
    {
        switch (lfg::LfgState(state))
        {
            case lfg::LFG_STATE_NONE:              return "none";
            case lfg::LFG_STATE_ROLECHECK:         return "rolecheck";
            case lfg::LFG_STATE_QUEUED:            return "queued";
            case lfg::LFG_STATE_PROPOSAL:          return "proposal";
            case lfg::LFG_STATE_DUNGEON:           return "dungeon";
            case lfg::LFG_STATE_FINISHED_DUNGEON:  return "finished-dungeon";
            case lfg::LFG_STATE_RAIDBROWSER:       return "raidbrowser";
            default:                               return "unknown";
        }
    }
}

char const* BotLfgMgr::LfgStateName(uint8 state)
{
    return LfgStateNameText(state);
}

BotLfgMgr* BotLfgMgr::instance()
{
    static BotLfgMgr instance;
    return &instance;
}

uint32 BotLfgMgr::ProposalAnswerDelayMs(ObjectGuid guid)
{
    return uint32(guid.GetCounter()) % 800;
}

void BotLfgMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    if (!bot || !bot->IsInWorld())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Dungeon.Enabled", false))
        return;

    AnswerRoleCheck(bot);
    AnswerProposal(bot);

    if (!sConfigMgr->GetBoolDefault("Bot.Dungeon.QueueWithoutPlayer", false))
        return;

    QueueParty();
}

void BotLfgMgr::AnswerRoleCheck(Player* bot)
{
    Group* group = bot->GetGroup();
    if (!group)
        return;
    ObjectGuid const gguid = group->GetGUID();
    if (!sLFGMgr->IsRoleCheckPending(gguid, bot->GetGUID()))
        return;

    sLFGMgr->UpdateRoleCheck(gguid, bot->GetGUID(), roles);
    TC_LOG_INFO("bots", "Bot '{}' answered the LFG role check of group {} with roles 0x{:02X} ({}).",
}

void BotLfgMgr::AnswerProposal(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    uint32 const proposalId = sLFGMgr->GetActiveProposalIdForPlayer(guid);
    if (!proposalId)
    {
        _seenProposals.erase(guid);
        return;
    }

    // Deferred by design: this runs from the bot's own AI tick, never from inside
    // LFGMgr's proposal/queue iteration, so UpdateProposal sees a settled table.
    // The first sighting only starts the per-bot stagger.
    uint32 const now = getMSTime();
    SeenProposal& seen = _seenProposals[guid];
    if (seen.Id != proposalId)
    {
        seen.Id = proposalId;
        seen.SeenMs = now;
        return;
    }

    if (getMSTimeDiff(seen.SeenMs, now) < ProposalAnswerDelayMs(guid))
        return;

    // Re-check right before answering: UpdateProposal silently no-ops on a
    // proposal that has gone (another member declined, or it expired), and this
    // bot would then believe it had answered.
    if (sLFGMgr->GetActiveProposalIdForPlayer(guid) != proposalId)
    {
        _seenProposals.erase(guid);
        return;
    }

    sLFGMgr->UpdateProposal(proposalId, guid, true);
    _seenProposals.erase(guid);
    TC_LOG_INFO("bots", "Bot '{}' accepted LFG proposal {} ({}).", bot->GetName(), proposalId,
        lfg::GetStateString(sLFGMgr->GetState(guid)));
}

void BotLfgMgr::QueueParty()
{
    uint32 const now = getMSTime();
    if (_nextQueueAttemptMs && now < _nextQueueAttemptMs)
        return;

    _nextQueueAttemptMs = now + BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS;

    uint32 const dungeonId = uint32(sConfigMgr->GetIntDefault("Bot.Dungeon.DungeonId", 0));
    if (!dungeonId)
    {
        TC_LOG_ERROR("bots", "Bot.Dungeon.DungeonId is not set; the bot dungeon queue has nowhere to queue for.");
        return;
    }

    uint32 const partySize = uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Dungeon.PartySize", MAX_GROUP_SIZE),
        1, int32(MAX_GROUP_SIZE)));
    if (partySize != MAX_GROUP_SIZE)
        TC_LOG_WARN("bots", "Bot.Dungeon.PartySize = {}: the dungeon finder only forms {}-member dungeon groups "
            "(1 tank, 1 healer, {} damage), so this party cannot resolve.", partySize, MAX_GROUP_SIZE, uint32(lfg::LFG_DPS_NEEDED));

    // Candidate pool: every logged-in bot that could queue right now, in a stable
    // (guid) order, so the party does not change between attempts. The gates are
    // the ones LFGMgr::JoinLfg would reject on, applied here so the reject shows as
    // a reason rather than as a silent no-op ("filler queued 4, only 3 in queue -
    // why?").
    struct Candidate
    {
        Player* Bot;
        uint8 AllowedRoles;
    };
    std::vector<Candidate> candidates;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        if (!bot->IsAlive())
        {
            TC_LOG_DEBUG("bots", "Bot '{}' is not a dungeon-queue candidate: dead.", bot->GetName());
            continue;
        }

        if (bot->InBattleground() || bot->InArena() || bot->InBattlegroundQueue())
        {
            TC_LOG_DEBUG("bots", "Bot '{}' is not a dungeon-queue candidate: in a battleground or its queue.", bot->GetName());
            continue;
        }

        if (bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER) || bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN))
        {
            TC_LOG_DEBUG("bots", "Bot '{}' is not a dungeon-queue candidate: deserter aura or the random-dungeon cooldown.",
                bot->GetName());
            continue;
        }

        std::map<ObjectGuid, uint32>::const_iterator refused = _refusedUntilMs.find(info.Guid);
        if (refused != _refusedUntilMs.end())
        {
            if (now < refused->second)
            {
                TC_LOG_DEBUG("bots", "Bot '{}' is not a dungeon-queue candidate yet: the finder refused its last join "
                    "({} ms left of the retry backoff).", bot->GetName(), refused->second - now);
                continue;
            }

            _refusedUntilMs.erase(refused);
        }

        candidates.push_back({ bot, AllowedLfgRoles(bot) });
    }

    // Keep the roles of the members already in the party (they hold their slot
    // across attempts and while the queue is in flight) and count what they
    // cover, then fill the deficits from the pool.
    for (std::map<ObjectGuid, uint8>::iterator it = party.begin(); it != party.end();)
    {
        if (ObjectAccessor::FindConnectedPlayer(it->first))
            ++it;
        else
        {
            TC_LOG_INFO("bots", "Bot {} (LFG role 0x{:02X}) left; replacing its party slot.", it->first.ToString(), it->second);
            it = party.erase(it);
        }
    }

    uint32 tanks = 0, healers = 0, damage = 0;
    for (std::pair<ObjectGuid const, uint8> const& member : party)

    for (Candidate const& candidate : candidates)
    {
            continue;


        if (role)
            party[candidate.Bot->GetGUID()] = role;
    }

    if (party.size() < partySize)

    // Join the members that are not in the finder at all. A member in any LFG
    // state (queued, role check, proposal, in the dungeon) is left alone: that is
    // the queue this manager is keeping filled.
    for (std::map<ObjectGuid, uint8>::iterator it = party.begin(); it != party.end();)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!bot)
        {
            it = party.erase(it);
            continue;
        }

        lfg::LfgState const stateBefore = sLFGMgr->GetState(it->first);
        if (stateBefore != lfg::LFG_STATE_NONE)
        {
            TC_LOG_DEBUG("bots", "Bot '{}' is already in LFG state {} ({}); not joining again.", bot->GetName(),
                LfgStateName(stateBefore), uint32(stateBefore));
            ++it;
            continue;
        }

        lfg::LfgDungeonSet dungeons;
        dungeons.insert(dungeonId);
        uint8 const role = it->second;
        uint8 const roles = uint8(role | lfg::PLAYER_ROLE_LEADER);
        sLFGMgr->JoinLfg(bot, roles, dungeons);

        // JoinLfg rejects silently: it returns without a result whenever a gate
        // matches (a deserter/cooldown aura, a battleground queue, the RBAC
        // permission, the level/gear/timeline locks, a random category with no
        // members, no teleport coordinates). Re-reading the state is the only way
        // to tell success from a silent no-op, so it is always done.
        lfg::LfgState const stateAfter = sLFGMgr->GetState(it->first);
        if (stateAfter == lfg::LFG_STATE_QUEUED || stateAfter == lfg::LFG_STATE_ROLECHECK || stateAfter == lfg::LFG_STATE_PROPOSAL)
        {
            TC_LOG_INFO("bots", "Bot '{}' queued for dungeon {} as {} (roles 0x{:02X}, state {}).", bot->GetName(), dungeonId,
                lfg::GetRolesString(role), roles, LfgStateName(stateAfter));
            ++it;
            continue;
        }

            BOT_LFG_REFUSED_BACKOFF_MS / 1000);
        _refusedUntilMs[it->first] = now + BOT_LFG_REFUSED_BACKOFF_MS;
        it = party.erase(it);
    }

}

void BotLfgMgr::StopBot(ObjectGuid guid)
{
    _assignment.erase(guid);
    _refusedUntilMs.erase(guid);
    _seenProposals.erase(guid);
}

std::vector<BotLfgStatus> BotLfgMgr::GetStatus() const
{
    std::vector<BotLfgStatus> statuses;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        BotLfgStatus status;
        status.Guid = info.Guid;
        status.Name = info.Name;
        status.State = uint8(sLFGMgr->GetState(info.Guid));
        status.OldState = uint8(sLFGMgr->GetOldState(info.Guid));
        status.ProposalId = sLFGMgr->GetActiveProposalIdForPlayer(info.Guid);

        if (assigned != _assignment.end())


        statuses.push_back(status);
    }

    return statuses;
}
