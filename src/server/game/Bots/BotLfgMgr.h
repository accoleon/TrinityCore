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

#ifndef TRINITYCORE_BOT_LFG_MGR_H
#define TRINITYCORE_BOT_LFG_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <vector>

class Player;

/// Per-bot LFG snapshot for `.bots dungeon status` (roadmap item 49).
struct BotLfgStatus
{
    ObjectGuid Guid;
    std::string Name;
    /// `lfg::LfgState` of the bot (NONE when it is not using the finder).
    uint8 State = 0;
    uint8 OldState = 0;
    /// The role the finder holds for it (`lfg::LfgRoles`). Only meaningful while
    /// the bot is in an LFG state.
    uint8 Roles = 0;
    /// The dungeon the bot queued for (0 when nothing is selected).
    uint32 DungeonId = 0;
    /// The join proposal waiting for this bot's answer, or 0.
    uint32 ProposalId = 0;
    /// The role this manager queued the bot with, so the command can show what
    /// the queue's own bookkeeping may not have (0 when the bot is not ours).
    uint8 AssignedRole = 0;
};

///
/// A bot has no client, so it never sends `CMSG_DF_JOIN` and never answers
/// `SMSG_LFG_PROPOSAL` / `SMSG_LFG_ROLE_CHECK_UPDATE`. This manager drives the
/// same state machine from the bot's own AI tick instead, through `LFGMgr`'s
/// entry points - it never builds or sends a packet:
///
///   * **Handshakes.** Each tick it answers the join proposal
///     The answer is *deferred* to the bot's next tick, never issued from inside
///     `LFGMgr::AddProposal`/`LFGMgr::Update` where the proposal and role-check
///     tables are mid-iteration, and it carries a small deterministic per-bot
///     stagger so a party does not answer in the same tick.
///
/// Every join is re-checked against the LFG state afterwards: `LFGMgr::JoinLfg`
/// rejects silently (a deserter or cooldown aura, a battleground queue, the
/// level/gear/timeline locks) and the state is the only diagnostic it leaves.
class TC_GAME_API BotLfgMgr
{
public:
    static BotLfgMgr* instance();

    BotLfgMgr(BotLfgMgr const&) = delete;
    BotLfgMgr(BotLfgMgr&&) = delete;
    BotLfgMgr& operator=(BotLfgMgr const&) = delete;
    BotLfgMgr& operator=(BotLfgMgr&&) = delete;

    /// Called every tick for every in-world bot (from BotAI::UpdateAI).
    void UpdateBot(Player* bot, uint32 diff);

    /// Forget a bot's per-bot state on logout.
    void StopBot(ObjectGuid guid);

    /// The LFG state of every logged-in bot, for `.bots dungeon status`.
    std::vector<BotLfgStatus> GetStatus() const;

    /// Stable English name of an `lfg::LfgState` value ("queued", "proposal", ...),
    /// for the command output and the logs. Deliberately not the localized
    /// `lfg::GetStateString`, which a log line cannot be grepped for.
    static char const* LfgStateName(uint8 state);

private:
    BotLfgMgr() = default;
    ~BotLfgMgr() = default;

    void AnswerRoleCheck(Player* bot);
    /// Answer an outstanding join proposal for the bot, deferred and staggered.
    void AnswerProposal(Player* bot);
    void QueueParty();

    /// Milliseconds a bot waits before it answers a proposal it has just seen;
    /// deterministic per bot so a party answers spread over the window instead of
    /// in one tick (the reference's `bot_id % 800`).
    static uint32 ProposalAnswerDelayMs(ObjectGuid guid);

    /// Next allowed party queue attempt (the whole party, not per bot).
    uint32 _nextQueueAttemptMs = 0;
    /// Bots the finder refused (level/gear/timeline lock, deserter aura, ...) and
    /// the time before which they are not tried again, so a party with one locked
    /// member seats a replacement instead of retrying the locked bot forever.
    std::map<ObjectGuid, uint32> _refusedUntilMs;
    /// Proposal the bot has seen and when, so the answer is deferred (and so a
    /// *new* proposal restarts the stagger instead of reusing the old one).
    struct SeenProposal
    {
        uint32 Id = 0;
        uint32 SeenMs = 0;
    };
    std::map<ObjectGuid, SeenProposal> _seenProposals;
};

#define sBotLfgMgr BotLfgMgr::instance()

#endif // TRINITYCORE_BOT_LFG_MGR_H
