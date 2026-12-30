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

// BotLfgMgr: the finder's handshakes, and the parties and raids the bots queue by themselves.

#include "BotLfgMgr.h"
#include "BotConfig.h"
#include "BotInstanceController.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotLfgMgrInternal.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotPoolMgr.h"
#include "BotRotationMgr.h"
#include "BotStageMgr.h"
#include "BotTalentMgr.h"
#include "DB2Stores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

using namespace BotLfgDetail;

namespace
{
    /// How long `QueueParty` waits between two attempts. Long enough that a
    /// refused join is not retried every tick (the LFG gates it hit - level,
    /// gear, timeline, a missing areatrigger - do not change in a second), short
    /// enough that a scripted test sees the party fill within a few seconds.
    constexpr uint32 BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS = 5000;

    /// How long a premade raid's membership must stay unchanged before its leader queues it.
    constexpr uint32 BOT_LFG_PREMADE_SETTLE_MS = 3000;

    /// The wait before a premade raid the finder did not take is tried again.
    constexpr uint32 BOT_LFG_PREMADE_RETRY_MS = 60000;

    /// How long a self-queue role slot stays open with no candidate whose current spec fills it before a
    /// candidate of another spec is seated in it (and respecced by `ApplyQueuedRoleSpec`). Bots log in and
    /// leave their runs one at a time, so a slot left open at one attempt is usually filled in spec a few
    /// attempts later; seating the first hybrid to arrive would respec it away from its build.
    constexpr uint32 BOT_LFG_OFF_SPEC_WAIT_MS = 60 * IN_MILLISECONDS;

    /// How long the human-side sweep waits between two passes. It walks every
    /// online session and (for a waiting player) the finder's lock map, so it is
    /// emphatically not a per-bot-tick job; a couple of seconds still fills a
    /// queue before a human notices the wait.
    constexpr uint32 BOT_LFG_HUMAN_SWEEP_INTERVAL_MS = 2000;

    /// The re-sends of a finder teleport refused for a state of the bot's own that ends by itself -
    /// its own teleport pending, falling, jumping (`BotLfgMgr::RetryRefusedLfgTeleport`): each waits
    /// for the bot to settle, the attempts are this far apart, and all of them fit well inside
    /// `Bot.Dungeon.StuckSeconds`.
    constexpr uint32 LFG_TELEPORT_RETRIES = 5;

    constexpr uint32 LFG_TELEPORT_RETRY_MS = 2 * IN_MILLISECONDS;

    /// How long one waiting human is left alone between two fill attempts. The
    /// sweep runs on its own clock; this keeps a wait that cannot be filled (an
    /// era-locked pool, an empty roster) from re-planning - and re-logging - every
    /// two seconds.
    constexpr uint32 BOT_LFG_HUMAN_RETRY_MS = 5000;

    /// True when `bot` is out of the finder (LFG state NONE) and in a group the finder did not form.
    bool InForeignGroup(Player const* bot)
    {
        Group const* group = bot->GetGroup();
        return group && !group->isLFGGroup() && sLFGMgr->GetState(bot->GetGUID()) == lfg::LFG_STATE_NONE;
    }

    /// The slot one more member of a `partySize`-member party takes: the first of
    /// tank / healer / damage its class can still fill, given the slots already
    /// covered in `tanks` / `healers` / `damage`. One member covers one slot, and
    /// the order is tank before healer before damage, the way
    /// `LFGMgr::CheckGroupRoles` prefers it and `CountDeclaredRole` reads it.
    /// Returns `PLAYER_ROLE_NONE` when the composition has no slot left for it.
    ///
    /// This is the fit `QueueParty` seats its candidate pool with. It is a shared
    /// helper because the role check a party's *own* join starts (`FitRoleCheckRole`)
    /// must seat the party by the same rule: the all-bot queue and a human's party
    /// cannot be allowed to disagree about who covers what.
    uint8 TakePartySlot(uint32& tanks, uint32& healers, uint32& damage, uint32 partySize, uint8 allowedRoles, uint32 parties = 1,
        PartyComposition const& composition = {})
    {
        if (tanks < composition.Tanks * parties && (allowedRoles & lfg::PLAYER_ROLE_TANK))
        {
            ++tanks;
            return lfg::PLAYER_ROLE_TANK;
        }

        if (healers < composition.Healers * parties && (allowedRoles & lfg::PLAYER_ROLE_HEALER))
        {
            ++healers;
            return lfg::PLAYER_ROLE_HEALER;
        }

        uint32 const wantedDamage = partySize > (composition.Tanks + composition.Healers) * parties
            ? partySize - (composition.Tanks + composition.Healers) * parties : 0;
        if (damage < wantedDamage && (allowedRoles & lfg::PLAYER_ROLE_DAMAGE))
        {
            ++damage;
            return lfg::PLAYER_ROLE_DAMAGE;
        }

        return lfg::PLAYER_ROLE_NONE;
    }

    /// The role a role check the *party's own* join started leaves for `bot`, or
    /// `PLAYER_ROLE_NONE` when its class can fill nothing at all.
    ///
    /// Such a check has no `_assignment` to answer from - a human formed a party
    /// of bots and clicked the finder - and the finder accepts the round only if
    /// its members cover exactly one slot each against `LFG_TANKS_NEEDED` /
    /// `LFG_HEALERS_NEEDED` / `LFG_DPS_NEEDED` (`LFGMgr::CheckGroupRoles`, which
    /// backtracks over a member that declared several roles). So the whole party
    /// is seated here the way `QueueParty` seats its all-bot pool: every member
    /// that already declared holds its declaration and counts against its slot,
    /// and everyone else - this bot included, at its turn - takes the first slot
    /// its class can still fill, in a stable (guid) order. A member that has not
    /// answered yet is seated by what its *class* can fill, which is the
    /// optimistic reading: a declaration is never wider than the capability it
    /// replaces, so an answer that lands later cannot take this bot's slot away,
    /// and the fit reads the same however the party's ticks interleave.
    ///
    /// The fit is then *shown to the finder* before anything is declared
    /// (`CheckGroupRoles` on the whole prospective declaration map). Tank before
    /// healer is not always the assignment a party needs - seating a paladin on
    /// the tank slot can strand the healer slot the party was counting on - so a
    /// fit that does not compose falls back to what this bot's class can fill,
    /// i.e. the multi-role declaration the finder's own backtracking handles. A
    /// party this fit cannot seat is therefore never one the finder would have
    /// accepted.
    uint8 FitRoleCheckRole(Player const* bot, Group* group, lfg::LfgRolesMap const& declared)
    {
        // A raid's role check is the raid finder's: each member answers with its spec's role and
        // LFGMgr::CheckRaidRoles seats the round. The 5-player fit below never runs on it: its
        // CheckGroupRoles backtracks over every hybrid of the whole raid.
        // A stage file's `finder_role` is the bot's answer whatever the party's composition: the stage put it
        // in that seat on purpose.
        if (uint8 const staged = sBotLfgMgr->GetStagedFinderRole(bot->GetGUID()))
            return staged;

        if (group->GetMembersCount() > MAX_GROUP_SIZE)
        {
            if (uint8 const queued = sBotLfgMgr->QueuedRole(bot))
                return queued;
            return uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER);
        }

        std::map<ObjectGuid, uint8> members;    // guid -> what its class can fill
        uint32 tanks = 0, healers = 0, damage = 0;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player* member = ref.GetSource();
            if (!member)
                continue;

            lfg::LfgRolesMap::const_iterator it = declared.find(member->GetGUID());
            uint8 const declaredRole = it == declared.end() ? lfg::PLAYER_ROLE_NONE : uint8(it->second & ~lfg::PLAYER_ROLE_LEADER);
            if (declaredRole)
                CountDeclaredRole(declaredRole, tanks, healers, damage);
            else
                members[member->GetGUID()] = uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
        }

        uint32 const partySize = group->GetMembersCount();

        // Seat the undeclared members by the shared rule, then let a member whose
        // current spec fills a slot take it (`PreferSpecSeats`).
        std::vector<SpecSeat> seats;
        seats.reserve(members.size());
        for (std::pair<ObjectGuid const, uint8> const& member : members)
        {
            Player const* memberPlayer = ObjectAccessor::FindConnectedPlayer(member.first);
            seats.push_back({ member.second, memberPlayer ? sBotLfgMgr->QueuedRole(memberPlayer) : uint8(lfg::PLAYER_ROLE_NONE),
                TakePartySlot(tanks, healers, damage, partySize, member.second) });
        }

        PreferSpecSeats(seats);

        std::map<ObjectGuid, uint8> prospective;
        uint8 fitted = lfg::PLAYER_ROLE_NONE;
        std::size_t index = 0;
        for (std::pair<ObjectGuid const, uint8> const& member : members)
        {
            uint8 const role = seats[index++].Seat;
            prospective[member.first] = role ? role : member.second;
            if (member.first == bot->GetGUID())
                fitted = role;
        }

        // The whole round this fit implies: the declarations already in place,
        // plus the slot each remaining member is seated in (or what its class can
        // fill, when the composition has no slot for it).
        for (GroupReference const& ref : group->GetMembers())
        {
            if (Player* member = ref.GetSource())
            {
                lfg::LfgRolesMap::const_iterator it = declared.find(member->GetGUID());
                uint8 const declaredRole = it == declared.end() ? lfg::PLAYER_ROLE_NONE : uint8(it->second & ~lfg::PLAYER_ROLE_LEADER);
                if (declaredRole)
                    prospective[member->GetGUID()] = declaredRole;
            }
        }

        lfg::LfgRolesMap check = prospective;
        if (fitted && lfg::LFGMgr::CheckGroupRoles(check))
            return fitted;

        // The fit does not compose, so answer the way this layer always did: with
        // what the class can fill, leaving the choice to the finder.
        return uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER);
    }

    /// One role bit out of an LFG role mask, most specific first - the same order
    /// `CountDeclaredRole` counts in and the same preference the finder's own
    /// composition rule narrows a hybrid to (`LFGMgr::CheckGroupRoles` removes
    /// damage, then healer, then tank until the party fits 1/1/3). Used to read a
    /// role out of a mask the finder holds, so a declaration of several roles
    /// resolves the way the queue will resolve it.
    uint8 PrimaryLfgRole(uint8 roles)
    {
        roles = uint8(roles & ~lfg::PLAYER_ROLE_LEADER);
        if (roles & lfg::PLAYER_ROLE_TANK)
            return lfg::PLAYER_ROLE_TANK;
        if (roles & lfg::PLAYER_ROLE_HEALER)
            return lfg::PLAYER_ROLE_HEALER;
        if (roles & lfg::PLAYER_ROLE_DAMAGE)
            return lfg::PLAYER_ROLE_DAMAGE;
        return lfg::PLAYER_ROLE_NONE;
    }
}

void BotLfgMgr::AnswerRoleCheck(Player* bot)
{
    Group* group = bot->GetGroup();
    if (!group)
        return;
    ObjectGuid const gguid = group->GetGUID();
    if (!sLFGMgr->IsRoleCheckPending(gguid, bot->GetGUID()))
        return;

    uint8 roles;
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(bot->GetGUID());
    if (assigned != _assignment.end())
        roles = uint8(assigned->second.Role | lfg::PLAYER_ROLE_LEADER);
    else
    {
        // A role check the *group's own* queue started - a human formed a party of
        // bots and clicked the finder, so nobody here assigned this bot. It answers
        // with the role the party's composition leaves for it: the same seat
        // `QueueParty` fits its all-bot party into, so the round reads as the
        // composition the finder checks. Never
        // `PLAYER_ROLE_LEADER` - leadership stays with the human who queued.
        //
        // Answering with everything the class could fill makes every bot declare
        // `Tank|Dps` (four warriors, say). The finder's own backtracking still accepts that
        // round and strips three of them back to damage at the proposal, but until then
        // the finder holds a two-role mask for each of them: the whole party reads
        // as four tanks (that is the tank of a `Tank|Dps` mask, and what the client's
        // role check shows), and this manager's
        // own human-side fill reads the same masks through `CountDeclaredRoles` -
        // tank first - so it would keep queueing damage bots onto a party that already
        // has its composition. The fitted declaration is the role each bot will
        // actually enter as.
        roles = FitRoleCheckRole(bot, group, sLFGMgr->GetRoleCheckRoles(gguid));
        if (roles == lfg::PLAYER_ROLE_NONE)
            roles = lfg::PLAYER_ROLE_DAMAGE;
    }

    sLFGMgr->UpdateRoleCheck(gguid, bot->GetGUID(), roles);
    GroupRow("finder", "queue", bot, sLFGMgr->GetDungeon(gguid, true)).Str("result", "role_check").UInt("roles", roles)
        .Str("role", lfg::GetRolesString(roles)).Emit();
}

void BotLfgMgr::ApplyQueuedRoleSpec(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();

    // A bot a stage file seated in a role apart from its specialization keeps its spec, talents and rotation:
    // it plays its own spec in the seat it queued for, as a player who queues off-role does.
    if (GetStagedFinderRole(guid))
        return;

    // The role this manager queued the bot with is exact: the composition (queue
    // slice) or the fill decided it, one bit per member.
    uint8 role = lfg::PLAYER_ROLE_NONE;
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end())
        role = assigned->second.Role;
    else
    {
        // A bot this manager did not queue - the member of a human's premade
        // party that answered the role check, or one placed by a previous
        // session. Only a *settled* state holds the finder's chosen role: while
        // the check runs, the entry still holds what the member declared (a
        // hybrid's mask), and `LFGMgr::UpdateRoleCheck` stores the narrowed
        // role - the same tank > healer > damage preference - when it finishes.
        switch (lfg::LfgState(sLFGMgr->GetState(guid)))
        {
            case lfg::LFG_STATE_QUEUED:
            case lfg::LFG_STATE_PROPOSAL:
            case lfg::LFG_STATE_DUNGEON:
            case lfg::LFG_STATE_FINISHED_DUNGEON:
                role = PrimaryLfgRole(sLFGMgr->GetRoles(guid));
                break;
            default:
                break;
        }
    }

    if (!role)
        return;

    uint32 previous = 0;
    sBotRotationMgr->ApplyRoleSpec(bot, role, &previous);

    // Remember the spec the respec moved the bot off, once per stay, so
    // the finder's exit points put it back. A premade human party's bot and a
    // generated bot have no assignment: they keep the role spec.
    if (previous)
    {
        // A restore parked by an earlier stay (combat) still names the true original.
        if (std::map<ObjectGuid, uint32>::iterator parked = _deferredSpecRestore.find(guid); parked != _deferredSpecRestore.end())
        {
            previous = parked->second;
            _deferredSpecRestore.erase(parked);
        }

        if (std::map<ObjectGuid, Assignment>::iterator seated = _assignment.find(guid);
            seated != _assignment.end() && !seated->second.RestoreSpecId)
            seated->second.RestoreSpecId = previous;
    }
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
    uint32 const now = getMSTime();
    SeenProposal& seen = _seenProposals[guid];
    if (seen.Id != proposalId)
    {
        seen.Id = proposalId;
        seen.TalentWaitMs = 0;
        return;
    }

    // The proposal is accepted once the bot's talent change has applied: out of combat that is this update's or the
    // next one's talent pass (`BotAI::UpdateAI`), well inside the proposal's time. A change still due after
    // `TalentWaitMaxMs` (a fight that goes on, a commit that never lands) does not let the proposal expire for the group:
    // the bot accepts without it.
    constexpr uint32 TalentWaitMaxMs = 15000;
    if (sBotTalentMgr->HasPendingChange(bot) && (!seen.TalentWaitMs || getMSTimeDiff(seen.TalentWaitMs, now) < TalentWaitMaxMs))
    {
        if (!seen.TalentWaitMs)
        {
            seen.TalentWaitMs = now;
            GroupRow("finder", "proposal", bot, 0, "bot").Str("result", "talents_pending").UInt("proposal", proposalId)
                .Bool("in_combat", bot->IsInCombat()).Emit();
        }
        return;
    }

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
    {
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        uint32 const dungeonId = assigned != _assignment.end() ? assigned->second.DungeonId
            : (selected.empty() ? 0 : *selected.begin());
        GroupRow("finder", "proposal", bot, dungeonId, "bot").Str("result", "accepted").UInt("proposal", proposalId)
            .Str("state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
    }
}

void BotLfgMgr::OnProposalReceived(ObjectGuid guid, uint32 proposalId)
{
    // The finder sends a proposal to every candidate, a real player included: only a
    // bot's manager has an interest (and a poll to replace).
    if (!proposalId || !sBotMgr->IsBotLoggedIn(guid))
        return;

    {
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        uint32 const dungeonId = assigned != _assignment.end() ? assigned->second.DungeonId
            : (selected.empty() ? 0 : *selected.begin());
        GroupRowOf("finder", "proposal", guid, dungeonId, ObjectGuid::Empty, 0).Str("result", "sent").UInt("proposal", proposalId)
            .Str("state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
    }

    // Never answered here: this runs inside `LFGMgr::Update`'s proposal iteration,
    // where the proposals table must not be touched. Recording the sighting is what
    // the per-bot poll does one tick later; the deferred answer in
    // `AnswerProposal` does the answering.
    SeenProposal& seen = _seenProposals[guid];
    if (seen.Id != proposalId)
    {
        seen.Id = proposalId;
    }
}

void BotLfgMgr::OnLfgTeleportRefused(ObjectGuid guid, ObjectGuid groupGuid, char const* reason)
{
    if (!sBotMgr->IsBotLoggedIn(guid))
        return;

    // A refusal of one of this manager's own re-sends lands here too: the attempts already
    // spent are kept, so a bot whose teleports keep colliding still stops at the limit.
    RefusedLfgTeleport& refused = _refusedLfgTeleports[guid];
    if (refused.Group != groupGuid)
        refused = RefusedLfgTeleport{ .Group = groupGuid, .Reason = reason, .Tries = 0, .NextTryMs = getMSTime() };

    GroupRowOf("finder", "teleport", guid, sLFGMgr->GetDungeon(groupGuid, true), groupGuid, 0).Str("result", "missed")
        .Str("reason", reason).UInt("tries", refused.Tries).UInt("of", LFG_TELEPORT_RETRIES).Emit();
}

void BotLfgMgr::RetryRefusedLfgTeleport(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    std::map<ObjectGuid, RefusedLfgTeleport>::iterator refused = _refusedLfgTeleports.find(guid);
    if (refused == _refusedLfgTeleports.end())
        return;

    // The run this re-send is for must still be the bot's: still in that LFG group, still
    // claimed by the finder. Anything else (rolled out, the group disbanded, the run left)
    // is some other path's to handle.
    Group* group = bot->GetGroup();
    if (!group || group->GetGUID() != refused->second.Group || !group->isLFGGroup()
        || sLFGMgr->GetState(guid) != lfg::LFG_STATE_DUNGEON)
    {
        GroupRowOf("finder", "teleport", guid, sLFGMgr->GetDungeon(refused->second.Group, true), refused->second.Group, 0)
            .Str("result", "dropped").Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("from_map", bot->GetMapId())
            .Str("now_group", group ? group->GetGUID().ToString() : std::string())
            .Str("lfg_state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    Map const* map = bot->GetMap();
    if (map && sLFGMgr->inLfgDungeonMap(guid, map->GetId(), map->GetDifficultyID()))
    {
        GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true), "bot").Str("result", "reached")
            .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    // The bot's own teleport is finished by `BotMgr::AcknowledgeTeleport` on its session tick;
    // until then `Player::TeleportTo` would refuse this one the same way.
    if (bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // Nor is a falling or jumping bot sent before it lands (LFG_TELEPORT_RESULT_FALLING again): a jump
    // ends with its spline, and a fall the client would have ended by `BotMgr::LandFromFall`. A bot
    // that never lands is `CheckStuckDungeonState`'s at `Bot.Dungeon.StuckSeconds`.
    if (bot->IsFalling() || bot->HasUnitState(UNIT_STATE_JUMPING))
        return;

    uint32 const now = getMSTime();
    if (int32(now - refused->second.NextTryMs) < 0)
        return;

    if (refused->second.Tries >= LFG_TELEPORT_RETRIES)
    {
        GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true)).Str("result", "gave_up")
            .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("from_map", bot->GetMapId()).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    ++refused->second.Tries;
    refused->second.NextTryMs = now + LFG_TELEPORT_RETRY_MS;
    GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true)).Str("result", "resent")
        .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("of", LFG_TELEPORT_RETRIES).UInt("from_map", bot->GetMapId()).Emit();

    // `TeleportPlayer` may remove the bot from the group (a refusal for another reason) or call
    // back into `OnLfgTeleportRefused`; `refused` is not used after this.
    sLFGMgr->TeleportPlayer(bot, false);
}

void BotLfgMgr::QueueParty()
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgQueueParty);
    uint32 const now = getMSTime();
    if (_nextQueueAttemptMs && now < _nextQueueAttemptMs)
        return;
    BotPerf::CountActed(BotPerf::Id::LfgQueueParty);

    _nextQueueAttemptMs = now + BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS;

    std::vector<uint32> const& dungeonIds = sBotConfig->Dungeon.DungeonIds;
    if (dungeonIds.empty())
    {
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "dungeon_id_not_set").Emit();
        return;
    }

    if (dungeonIds.size() == 1)
    {
        QueuePartyFor(dungeonIds.front(), now, false);
        return;
    }

    // Several dungeons draw from one guid-ordered candidate pool, and the pool is
    // usually over-committed (`PartiesPerDungeon` x the ids x the group size is
    // about the whole bot pool). Asked in list order with a whole quota each, the
    // first ids took every free bot and the last one starved (the last of
    // several starved). So each
    // attempt starts one id further down the list, and each dungeon seats at most
    // one group's composition per attempt: the pool is dealt out a group at a time.
    std::size_t const count = dungeonIds.size();
    std::size_t const first = _queueRotation % count;
    _queueRotation = uint32((first + 1) % count);
    for (std::size_t i = 0; i < count; ++i)
        QueuePartyFor(dungeonIds[(first + i) % count], now, true);
}

void BotLfgMgr::QueuePremadeRaids(std::vector<Player*> const& bots)
{
    uint32 const now = getMSTime();
    if (sBotStageMgr->IsRunning())
        return;

    std::vector<uint32> const raidIds = RaidQueueDungeonIds();
    uint32 const maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    std::set<ObjectGuid> seen;
    for (Player* leader : bots)
    {
        Group* group = leader->GetGroup();
        if (!group || !group->isRaidGroup() || group->isLFGGroup() || group->GetLeaderGUID() != leader->GetGUID())
            continue;

        ObjectGuid const gguid = group->GetGUID();
        seen.insert(gguid);
        PremadeRaid& watch = _premadeRaids[gguid];
        lfg::LfgState const groupState = sLFGMgr->GetState(gguid);

        if (groupState != lfg::LFG_STATE_NONE)
        {
            watch.Queued = true;
            continue;
        }

        // Back out of the finder without becoming its group: the role check failed or the group left the queue.
        if (watch.Queued)
        {
            watch.Queued = false;
            watch.RetryAfterMs = now + BOT_LFG_PREMADE_RETRY_MS;
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): left the raid finder queue without a raid (role check failed or the queue was left); next try in {} s",
                gguid.ToString(), leader->GetName(), group->GetMembersCount(), BOT_LFG_PREMADE_RETRY_MS / 1000);
        }

        if (sBotMgr->GetBotGoal(leader) != BotGoal::Raiding || leader->GetLevel() != maxLevel || raidIds.empty())
            continue;

        // Fully formed: nobody invited and the membership unchanged for the settle time, every member online.
        uint32 const members = group->GetMembersCount();
        bool allOnline = group->GetInviteeCount() == 0;
        lfg::LfgRolesMap roles;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player* member = ref.GetSource();
            if (!member || !member->IsInWorld() || member->GetTeleportState() != TeleportState::NotTeleporting)
            {
                allOnline = false;
                break;
            }
            uint8 role = QueuedRole(member);
            roles[member->GetGUID()] = role ? role : uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
        }
        if (!allOnline || members != watch.Members)
        {
            watch.Members = allOnline ? members : 0;
            watch.SinceMs = now;
            continue;
        }
        if (getMSTimeDiff(watch.SinceMs, now) < BOT_LFG_PREMADE_SETTLE_MS || (watch.RetryAfterMs && now < watch.RetryAfterMs))
            continue;

        uint32 wingId = 0;
        for (uint32 id : raidIds)
            if (lfg::LFGDungeonData const* wing = sLFGMgr->GetLFGDungeon(id); wing && wing->IsRaidFinder() && members <= wing->GroupSize())
            {
                wingId = id;
                break;
            }

        watch.RetryAfterMs = now + BOT_LFG_PREMADE_RETRY_MS;
        if (!wingId)
        {
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): not queued, no Bot.Raid.DungeonId raid finder wing takes {} members",
                gguid.ToString(), leader->GetName(), members, members);
            continue;
        }

        uint8 tanks = 0, healers = 0, damage = 0;
        sLFGMgr->GetDungeonRoleCounts(wingId, tanks, healers, damage);
        lfg::LfgRolesMap check = roles;
        if (!lfg::LFGMgr::CheckRaidRoles(check, tanks, healers, damage, false))
        {
            uint32 t = 0, h = 0, d = 0;
            for (std::pair<ObjectGuid const, uint8> const& member : roles)
                CountDeclaredRole(member.second, t, h, d);
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): not queued for raid finder wing {}, its roles ({} tank, {} healer, {} damage queued) do not fit the wing's {}/{}/{}",
                gguid.ToString(), leader->GetName(), members, wingId, t, h, d, tanks, healers, damage);
            continue;
        }

        lfg::LfgDungeonSet dungeons = { wingId };
        uint8 const leaderRole = roles[leader->GetGUID()];
        sLFGMgr->JoinLfg(leader, uint8(leaderRole | lfg::PLAYER_ROLE_LEADER), dungeons);
        lfg::LfgState const after = sLFGMgr->GetState(gguid);
        if (after == lfg::LFG_STATE_ROLECHECK || after == lfg::LFG_STATE_QUEUED || after == lfg::LFG_STATE_PROPOSAL)
        {
            watch.Queued = true;
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): queued for raid finder wing {} through its leader, role check {}",
                gguid.ToString(), leader->GetName(), members, wingId, LfgStateNameText(uint8(after)));
        }
        else
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): the raid finder refused the join for wing {} (group lfg state {}); next try in {} s",
                gguid.ToString(), leader->GetName(), members, wingId, LfgStateNameText(uint8(after)), BOT_LFG_PREMADE_RETRY_MS / 1000);
    }

    for (std::map<ObjectGuid, PremadeRaid>::iterator it = _premadeRaids.begin(); it != _premadeRaids.end();)
        it = seen.count(it->first) ? std::next(it) : _premadeRaids.erase(it);
}

bool BotLfgMgr::EnterStagedGroup(Player* leader, uint32 dungeonId, uint32 blockEndMs, std::string& reply)
{
    Group* group = leader->GetGroup();
    uint32 const members = group ? group->GetMembersCount() : 1;
    auto refuse = [&](std::string const& why)
    {
        reply = "finder entry refused: " + why;
        GroupRow("finder", "instant", leader, dungeonId).Str("result", "refused").Str("why", why).UInt("dungeon", dungeonId)
            .UInt("members", members).Emit();
        TC_LOG_INFO("bots", "Staged group (leader {}, {} members): {}", leader->GetName(), members, reply);
        return false;
    };

    if (!group || group->GetLeaderGUID() != leader->GetGUID())
        return refuse("the leader leads no group");

    bool const raid = group->isRaidGroup();
    if (!dungeonId)
    {
        std::vector<uint32> const& ids = raid ? sBotConfig->Raid.DungeonIds : sBotConfig->Dungeon.DungeonIds;
        for (uint32 id : ids)
            if (lfg::LFGDungeonData const* wing = sLFGMgr->GetLFGDungeon(id); wing && (!raid || (wing->IsRaidFinder() && members <= wing->GroupSize())))
            {
                dungeonId = id;
                break;
            }
        if (!dungeonId)
            return refuse(raid ? Trinity::StringFormat("no Bot.Raid.DungeonId raid finder wing takes {} members", members)
                : std::string("Bot.Dungeon.DungeonId names no dungeon"));
    }

    lfg::LFGDungeonData const* dungeon = sLFGMgr->GetLFGDungeon(dungeonId);
    if (!dungeon)
        return refuse(Trinity::StringFormat("{} is not an LFG dungeon", dungeonId));
    if (raid && !dungeon->IsRaidFinder())
        return refuse(Trinity::StringFormat("dungeon {} is not a raid finder wing", dungeonId));
    uint32 const size = dungeon->IsRaidFinder() ? dungeon->GroupSize() : uint32(MAX_GROUP_SIZE);
    if (members > size)
        return refuse(Trinity::StringFormat("dungeon {} takes {} members, the group has {}", dungeonId, size, members));

    lfg::LfgRolesMap roles;
    for (GroupReference const& ref : group->GetMembers())
    {
        Player* member = ref.GetSource();
        if (!member || !member->IsInWorld() || member->GetTeleportState() != TeleportState::NotTeleporting)
            return refuse(Trinity::StringFormat("member {} is not in world", member ? member->GetName() : std::string("?")));
        // The finder refuses to teleport a dead or exhausted member and rolls it out of the group. A bot sent out
        // of an earlier run may stand in deep water: the entry point of a character made at a start position at sea.
        RaiseForStage(member);
        member->ResetMirrorTimer(MIRROR_TIMER_FATIGUE);
        uint8 const role = QueuedRole(member);
        roles[member->GetGUID()] = role ? role : uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
    }

    uint8 tanks = 0, healers = 0, damage = 0;
    sLFGMgr->GetDungeonRoleCounts(dungeonId, tanks, healers, damage);
    lfg::LfgRolesMap check = roles;
    if (!lfg::LFGMgr::CheckRaidRoles(check, tanks, healers, damage, false))
    {
        uint32 t = 0, h = 0, d = 0;
        CountDeclaredRoles(roles, t, h, d);
        return refuse(Trinity::StringFormat("its roles ({} tank, {} healer, {} damage queued) do not fit dungeon {}'s {}/{}/{}",
            t, h, d, dungeonId, tanks, healers, damage));
    }

    ObjectGuid const premade = group->GetGUID();
    std::string error;
    // `group` may be disbanded by the call: its members move into the finder's own group.
    ObjectGuid const made = sLFGMgr->MakeGroupFromPremade(group, dungeonId, roles, error);
    if (made.IsEmpty())
        return refuse(error);

    uint32 const ms = getMSTimeDiff(blockEndMs, getMSTime());
    reply = Trinity::StringFormat("entered finder dungeon {} ({}) as LFG group {}: {} members, {} ms after the block", dungeonId, dungeon->name,
        made.ToString(), members, ms);
    GroupRow("finder", "instant", leader, dungeonId).Str("result", "joined").UInt("dungeon", dungeonId).UInt("members", members)
        .UInt("ms", ms).Str("premade", premade.ToString()).Str("lfg_state", LfgStateName(uint8(sLFGMgr->GetState(made)))).Emit();
    TC_LOG_INFO("bots", "Staged group {} (leader {}): {}", premade.ToString(), leader->GetName(), reply);
    // A way out still pending from an earlier run must not take a member out of this one.
    for (auto const& [guid, role] : roles)
        _botsToSendOut.erase(guid);
    RegisterStagedGroup(made, 0, Trinity::StringFormat("finder {}", dungeonId));
    return true;
}

void BotLfgMgr::QueueRaids()
{
    uint32 const now = getMSTime();
    if (_nextRaidQueueAttemptMs && now < _nextRaidQueueAttemptMs)
        return;

    _nextRaidQueueAttemptMs = now + BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS;

    // A running stage file is still forming its bots (a `raid` block groups them after every bot's lines):
    // the raid queue seats nobody until it ends, so a staged premade queues whole through its leader.
    if (sBotStageMgr->IsRunning())
        return;

    std::vector<uint32> const& raidIds = sBotConfig->Raid.DungeonIds;
    if (raidIds.empty())
    {
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "raid_dungeon_id_not_set").Emit();
        return;
    }

    // The raiding pool's seats are kept clean here too: the sweep that does it for the dungeon half runs only
    // with `Bot.Dungeon.Enabled`.
    PruneStaleAssignments();

    // The raid wings share the raiding pool one group at a time, as `QueueParty` shares a dungeon list.
    for (uint32 raidId : raidIds)
        QueuePartyFor(raidId, now, raidIds.size() > 1, QueuePool::Raiding);
}

void BotLfgMgr::EmitCandidate(Player* bot, uint32 dungeonId, char const* verdict, char const* reason, std::string const& detail)
{
    std::string const key = Trinity::StringFormat("{}|{}|{}", verdict, reason, detail);
    std::string& last = _candidateLogged[{ bot->GetGUID(), dungeonId }];
    if (last == key)
        return;
    last = key;
    BotEvent ev = GroupRow("finder", "candidate", bot, dungeonId);
    ev.UInt("dungeon", dungeonId).Str("verdict", verdict).Str("reason", reason);
    if (!detail.empty())
        ev.Str("detail", detail);
    ev.Emit();
}

void BotLfgMgr::QueuePartyFor(uint32 dungeonId, uint32 now, bool oneGroupPerAttempt, QueuePool pool)
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgQueuePartyFor);
    bool const raidPool = pool == QueuePool::Raiding;
    // Parties kept queued at once for this dungeon: the quota scales the
    // party size and the role slots, the finder forms the groups. With
    // `oneGroupPerAttempt` (a list of dungeons) one attempt adds at most one group's
    // composition to the party; the quota is reached over several attempts.
    // The raiding pool keeps `Bot.Raid.PartiesPerWing` groups queued per wing, each of the wing's composition.
    uint32 const parties = raidPool ? uint32(std::clamp(sBotConfig->Raid.PartiesPerWing, 1, 20))
        : uint32(std::clamp(sBotConfig->Dungeon.PartiesPerDungeon, 1, 500));

    // One group's composition is the dungeon's own (1/1/3, or 2/5/18 for a raid finder wing), and
    // `Bot.Dungeon.PartySize` 0 keeps the party at that size; any other value is an override the finder
    // can only form a group from when it equals the dungeon's size.
    PartyComposition const composition = CompositionOf(dungeonId);
    int32 const configuredSize = raidPool ? 0 : sBotConfig->Dungeon.PartySize;
    uint32 const groupSize = configuredSize > 0
        ? uint32(std::clamp(configuredSize, 1, int32(composition.Size()))) : composition.Size();
    uint32 const partySize = groupSize * parties;
    if (groupSize != composition.Size())
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "party_size").Int("configured", configuredSize)
            .UInt("dungeon_size", composition.Size()).UInt("dungeon", dungeonId).UInt("tanks", composition.Tanks)
            .UInt("healers", composition.Healers).UInt("damage", composition.Damage).Emit();

    // The pinned dungeon's own entry, which is what the finder's lock map is keyed
    // by, and its expansion, which is what the era test in that map is about.
    uint32 const targetEntry = sLFGMgr->GetLFGDungeonEntry(dungeonId);
    Optional<uint8> const targetExpansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);

    RefillShortDungeonRuns(dungeonId, groupSize, now);

    // Candidate pool: every logged-in bot that could queue right now, in a stable
    // (guid) order, so the party does not change between attempts. The gates are
    // the ones LFGMgr::JoinLfg would reject on, applied here so the reject shows as
    // a reason rather than as a silent no-op ("filler queued 4, only 3 in queue -
    // why?").
    //
    // The last gate is the finder's own lock map for the pinned dungeon. Without it this list drafts bots the join then refuses - the
    // ContentTuning level band and the Chromie Time era mask are in that map, not in
    // `AllowedLfgRoles` - so a pinned dungeon the pool's levels or era do not cover
    // makes the attempt loop rotate the same bots in and out forever (`Only 4/5 ...
    // Only 1/5 ... Only 0/5 ... Only 4/5`), and the "only N/M are eligible" line
    // blames the classes for a level band. A candidate the finder will not accept is
    // not a candidate.
    struct Candidate
    {
        Player* Bot;
        uint8 AllowedRoles;
        /// The Chromie Time record to enter before the join (0 = the bot's timeline already covers the dungeon).
        uint32 EraRecordId = 0;
        /// Why it is a candidate (open / era_match) and the era match's words, for its
        /// `finder.candidate` row - written once the fill below has decided whether it is surplus.
        char const* Reason = "open";
        std::string Detail;
    };
    std::vector<Candidate> candidates;
    // What the "only N/M are eligible" line below has to explain: the online bots
    // this loop passed over, split into the finder's lock-map causes and everything
    // else, so the line names the real gate instead of guessing at the classes.
    uint32 onlineBots = 0;
    uint32 lockedBand = 0, lockedEra = 0, lockedOther = 0;
    uint32 const maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    bool const raidQueueOn = !raidPool && sBotConfig->Raid.Enabled;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        // The raiding pool is the max-level bots the guide selection handed to raiding; the dungeon pool leaves
        // them to it while the raid queue is on. Neither writes a candidate row for the other pool's bots.
        bool const raiding = sBotMgr->GetBotGoal(bot) == BotGoal::Raiding;
        if (raidPool && (!raiding || bot->GetLevel() != maxLevel))
            continue;
        if (raidQueueOn && raiding)
            continue;

        ++onlineBots;

        if (!bot->IsAlive())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "dead");
            continue;
        }

        if (bot->InBattleground() || bot->InArena() || bot->InBattlegroundQueue())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "battleground");
            continue;
        }

        if (bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER) || bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "deserter");
            continue;
        }

        if (bot->GetGroup())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "in_group");
            continue;
        }

        // A staged bot plays the run its stage file set up; once it has left a run it waits for the next staging.
        if (_stagedRunDone.count(info.Guid))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "staged_run_done");
            continue;
        }

        // A bot joins a queue with its build applied, as a player changes talents before queueing for a fight.
        if (sBotTalentMgr->HasPendingChange(bot))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "talents_pending");
            continue;
        }

        // A bot whose way out of its last run is still pending (`_botsToSendOut`) is not seated again until
        // it is out: seated at once, the finder's teleport put it in the next instance and the pending send-out then
        // took it out of that one.
        if (_botsToSendOut.count(info.Guid))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "leaving_run");
            continue;
        }

        // The mirror of the fill's own exclusion (it passes over a self-queue
        // member): a bot a waiting player's fill has seated must not be re-seated
        // here, because the seating would overwrite the assignment that carries its
        // timeline restore (and its queue entry is already spoken for).
        std::map<ObjectGuid, Assignment>::const_iterator seated = _assignment.find(info.Guid);
        if (seated != _assignment.end() && seated->second.SelfQueue && seated->second.DungeonId != dungeonId)
            continue; // queued for another configured dungeon

        if (seated != _assignment.end() && !seated->second.SelfQueue)
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "seated_by_fill", Trinity::StringFormat("dungeon {}", seated->second.DungeonId));
            continue;
        }

        std::map<ObjectGuid, uint32>::const_iterator refused = _refusedUntilMs.find(info.Guid);
        if (refused != _refusedUntilMs.end())
        {
            if (now < refused->second)
            {
                EmitCandidate(bot, dungeonId, "not_candidate", "join_backoff");
                continue;
            }

            _refusedUntilMs.erase(refused);
        }

        if (targetEntry)
        {
            if (Optional<lfg::LfgLockInfoData> const locked = sLFGMgr->GetDungeonLock(info.Guid, dungeonId))
            {
                uint32 const status = locked->lockStatus;

                // The era match: a bot only locked out by
                // its timeline is not ineligible - the wait fill moves it into the
                // dungeon's era before the join, and so does this queue. The join
                // below re-reads the lock map after the move, so a restriction that
                // was not the era one still ends in a skip.
                if (status == lfg::LFG_LOCKSTATUS_HAS_RESTRICTION)
                {
                    std::string eraWhy;
                    if (uint32 const record = EraRecordToQueue(bot, dungeonId, eraWhy))
                    {
                        candidates.push_back({ bot, AllowedLfgRoles(bot), record, "era_match", eraWhy });
                        continue;
                    }
                }

                if (status == lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL || status == lfg::LFG_LOCKSTATUS_TOO_HIGH_LEVEL)
                    ++lockedBand;
                else
                {
                    // The era cause is a pure function of the mask and the dungeon's
                    // expansion (`LfgLockDetailReason` makes the same test): a mask
                    // that does not cover it is at least the era one, everything else
                    // under `HAS_RESTRICTION` is the finder's other two causes.
                    uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
                    if (status == lfg::LFG_LOCKSTATUS_HAS_RESTRICTION && mask && targetExpansion
                        && !(mask & (1u << *targetExpansion)))
                        ++lockedEra;
                    else
                        ++lockedOther;
                }

                EmitCandidate(bot, dungeonId, "not_candidate", "locked",
                    LfgLockDetailReason(bot, targetExpansion ? uint32(*targetExpansion) : 0, status));
                continue;
            }
        }

        candidates.push_back({ bot, AllowedLfgRoles(bot) });
    }

    // Keep the roles of the members already in the party (they hold their slot
    // across attempts and while the queue is in flight) and count what they
    // cover, then fill the deficits from the pool.
    std::map<ObjectGuid, uint8> party;
    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
        if (entry.second.SelfQueue && entry.second.DungeonId == dungeonId)
            party[entry.first] = entry.second.Role;

    for (std::map<ObjectGuid, uint8>::iterator it = party.begin(); it != party.end();)
    {
        // A grouped member keeps its slot: the dungeon run holds the party's quota until
        // it leaves the finder, so each configured dungeon runs at most
        // `PartiesPerDungeon` parties at once. The quota alone does not
        // share an over-committed pool out - the rotation and the per-attempt cap in
        // `QueueParty` do.
        Player* const member = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!member)
        {
            GroupRowOf("finder", "queue", it->first, dungeonId, ObjectGuid::Empty, 0).Str("result", "replaced")
                .UInt("roles", it->second).Str("why", "logged_out").Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // A seat (a saved one, adopted at login, included) whose bot the pool no longer takes - the raiding pool's
        // bot that left the raiding goal or the maximum level - is given up while the bot is in no LFG state;
        // a bot in the finder's hands or in its run keeps it.
        bool const raiding = sBotMgr->GetBotGoal(member) == BotGoal::Raiding;
        bool const poolTakes = raidPool ? raiding && member->GetLevel() == maxLevel : !(raidQueueOn && raiding);
        if (!poolTakes && sLFGMgr->GetState(it->first) == lfg::LFG_STATE_NONE && !member->GetGroup())
        {
            GroupRow("finder", "queue", member, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", raidPool ? "not_raiding" : "raiding").Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // A seat whose bot is out of the finder and in a group the finder did not form (a premade raid, a party a
        // player invited it to) is given up: the bot's own entry was dropped when it joined, and joining it again
        // would queue that whole group with the bot as its role check's leader. A premade raid led by a raiding bot
        // queues through its leader (`QueuePremadeRaids`).
        if (InForeignGroup(member))
        {
            GroupRow("finder", "queue", member, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", "joined_group").UInt("group_size", member->GetGroup()->GetMembersCount()).Emit();
            _assignment.erase(it->first);
            _queueKeptLogged.erase(it->first);
            it = party.erase(it);
            continue;
        }
        ++it;
    }

    std::map<ObjectGuid, uint32> eraToEnter;
    std::set<ObjectGuid> surplus;   // the candidates the full party passed over this attempt
    uint32 tanks = 0, healers = 0, damage = 0;
    for (std::pair<ObjectGuid const, uint8> const& member : party)
        CountDeclaredRole(member.second, tanks, healers, damage);

    // The new seats, by the shared rule: first `TakePartySlot` in candidate (guid)
    // order, then the spec match - a candidate whose current spec
    // fills a slot takes it from one the respec would have moved, never leaving a
    // slot the first pass filled empty (`PreferSpecSeats`).
    //
    // With `oneGroupPerAttempt` the slots this attempt may fill are the members
    // already counted plus one group's composition, each role capped by the quota
    //: `TakePartySlot` gets those totals as a single party's composition,
    // so its caps are this attempt's caps and the role order is unchanged.
    uint32 const quotaDamage = partySize > (composition.Tanks + composition.Healers) * parties
        ? partySize - (composition.Tanks + composition.Healers) * parties : 0;
    PartyComposition attemptComposition = composition;
    uint32 attemptParties = parties;
    uint32 attemptSize = partySize;
    if (oneGroupPerAttempt)
    {
        uint32 const groupDamage = groupSize > composition.Tanks + composition.Healers
            ? groupSize - composition.Tanks - composition.Healers : 0;
        attemptComposition.Tanks = std::min(composition.Tanks * parties, tanks + composition.Tanks);
        attemptComposition.Healers = std::min(composition.Healers * parties, healers + composition.Healers);
        attemptComposition.Damage = std::min(quotaDamage, damage + groupDamage);
        attemptParties = 1;
        attemptSize = attemptComposition.Size();
    }

    // The role a candidate's own spec fills: its current spec, or the spec a pending restore puts back
    // (a bot respecced for its last run that left it in combat still holds the run's spec).
    auto specRoleOf = [this](Player const* bot) -> uint8
    {
        if (uint8 const staged = GetStagedFinderRole(bot->GetGUID()))
            return staged;
        if (uint32 const pending = GetPendingRestoreSpec(bot->GetGUID()))
            return SpecLfgRole(bot->GetClass(), bot->GetLevel(), pending);
        return SpecLfgRole(bot);
    };

    // The new seats. First pass: each candidate takes a slot of the role its spec fills, in candidate
    // (guid) order; a candidate with no spec role (below the specialization level, the Initial spec)
    // takes any slot its class can fill. Second pass: a slot still open after `BOT_LFG_OFF_SPEC_WAIT_MS`
    // of attempts (and, for the raiding pool, with no candidate arriving or leaving for as long) takes a
    // candidate whose spec role is full, which `ApplyQueuedRoleSpec` respecs.
    std::vector<Candidate const*> fresh;
    std::vector<SpecSeat> seats;
    uint32 seatedNow = uint32(party.size());
    for (Candidate const& candidate : candidates)
    {
        if (party.find(candidate.Bot->GetGUID()) != party.end())
            continue;

        uint8 const allowed = uint8(candidate.AllowedRoles & ~lfg::PLAYER_ROLE_LEADER);
        uint8 const specRole = specRoleOf(candidate.Bot);
        uint8 const inSpec = specRole ? uint8(allowed & specRole) : allowed;
        uint8 role = lfg::PLAYER_ROLE_NONE;
        if (seatedNow < partySize && inSpec)
            role = TakePartySlot(tanks, healers, damage, attemptSize, inSpec, attemptParties, attemptComposition);

        if (role)
            ++seatedNow;

        fresh.push_back(&candidate);
        seats.push_back({ allowed, specRole, role });
    }

    uint32 const wantedTanks = attemptComposition.Tanks * attemptParties;
    uint32 const wantedHealers = attemptComposition.Healers * attemptParties;
    uint32 const wantedDamage = attemptSize > (attemptComposition.Tanks + attemptComposition.Healers) * attemptParties
        ? attemptSize - (attemptComposition.Tanks + attemptComposition.Healers) * attemptParties : 0;
    // The raiding pool also waits for its candidates to settle: a roster that leaves a wing comes back over
    // several attempts, and a slot is not given off spec while bots of the pool are still arriving.
    bool poolSettled = true;
    if (raidPool)
    {
        uint64 signature = candidates.size();
        for (Candidate const& candidate : candidates)
            signature = signature * 1000003u ^ candidate.Bot->GetGUID().GetCounter();
        PoolSettle& settle = _poolSettle[dungeonId];
        if (settle.Signature != signature || !settle.SinceMs)
            settle = { signature, now };
        poolSettled = getMSTimeDiff(settle.SinceMs, now) >= BOT_LFG_OFF_SPEC_WAIT_MS;
    }

    uint8 offSpecRoles = 0;
    for (auto const& [roleBit, open] : { std::pair<uint8, bool>{ uint8(lfg::PLAYER_ROLE_TANK), tanks < wantedTanks },
        { uint8(lfg::PLAYER_ROLE_HEALER), healers < wantedHealers }, { uint8(lfg::PLAYER_ROLE_DAMAGE), damage < wantedDamage } })
    {
        std::pair<uint32, uint8> const key{ dungeonId, roleBit };
        if (!open)
        {
            _roleOpenSinceMs.erase(key);
            continue;
        }

        uint32& since = _roleOpenSinceMs.try_emplace(key, now).first->second;
        if (poolSettled && getMSTimeDiff(since, now) >= BOT_LFG_OFF_SPEC_WAIT_MS)
            offSpecRoles |= roleBit;
    }

    if (offSpecRoles)
    {
        for (std::size_t i = 0; i < fresh.size() && seatedNow < partySize; ++i)
        {
            SpecSeat& seat = seats[i];
            if (seat.Seat)
                continue;

            uint8 const offSpec = uint8(seat.Allowed & offSpecRoles);
            if (!offSpec)
                continue;

            if (uint8 const role = TakePartySlot(tanks, healers, damage, attemptSize, offSpec, attemptParties, attemptComposition))
            {
                seat.Seat = role;
                ++seatedNow;
                GroupRow("finder", "queue", fresh[i]->Bot, dungeonId).Str("result", "off_spec_seat")
                    .Str("role", lfg::GetRolesString(role)).Str("spec_role", lfg::GetRolesString(seat.SpecRole))
                    .UInt("spec", uint32(fresh[i]->Bot->GetPrimarySpecialization()))
                    .UInt("open_s", BOT_LFG_OFF_SPEC_WAIT_MS / IN_MILLISECONDS).Emit();
            }
        }
    }

    for (std::size_t i = 0; i < fresh.size(); ++i)
    {
        Candidate const& candidate = *fresh[i];
        uint8 const role = seats[i].Seat;
        if (role)
        {
            party[candidate.Bot->GetGUID()] = role;
            if (candidate.EraRecordId)
                eraToEnter[candidate.Bot->GetGUID()] = candidate.EraRecordId;
        }
    }

    for (std::size_t i = 0; i < fresh.size(); ++i)
    {
        // A bot passed over only because the party already holds every slot is
        // *surplus*, not ineligible - the two must not read the same, so
        // a surplus bot is told apart from one the finder refused. The eligibility reasons are logged as the candidate list is
        // built ("is not a dungeon-queue candidate: ..."), so this is the line
        // that separates the two.
        if (!seats[i].Seat && party.size() >= partySize)
        {
            EmitCandidate(fresh[i]->Bot, dungeonId, "surplus", "party_full");
            surplus.insert(fresh[i]->Bot->GetGUID());
        }
        // A bot the quota still has a slot for, passed over only because this
        // attempt already seated its one group of that role: it is
        // surplus for this attempt, and the next one (or another dungeon) seats it.
        else if (!seats[i].Seat && oneGroupPerAttempt)
        {
            uint8 const allowed = fresh[i]->AllowedRoles;
            if (((allowed & lfg::PLAYER_ROLE_TANK) && tanks < composition.Tanks * parties)
                || ((allowed & lfg::PLAYER_ROLE_HEALER) && healers < composition.Healers * parties)
                || ((allowed & lfg::PLAYER_ROLE_DAMAGE) && damage < quotaDamage))
            {
                EmitCandidate(fresh[i]->Bot, dungeonId, "surplus", "attempt_cap");
                surplus.insert(fresh[i]->Bot->GetGUID());
            }
        }
    }

    for (Candidate const& candidate : candidates)
        if (!surplus.count(candidate.Bot->GetGUID()))
            EmitCandidate(candidate.Bot, dungeonId, "candidate", candidate.Reason, candidate.Detail);

    if (party.size() < partySize)
    {
        // Name the *real* reason. "A slot needs a class that can
        // declare its role" is only one of them, and it was the one this line always
        // claimed - so a pool drafted and refused for its level band read as a class
        // problem and sent the operator hunting for hybrids. The three numbers below
        // separate them: what the candidates the finder accepts can declare, and how
        // the rest of the online pool was passed over.
        uint32 canTanks = 0, canHealers = 0, canDamage = 0;
        for (Candidate const& candidate : candidates)
        {
            canTanks += (candidate.AllowedRoles & lfg::PLAYER_ROLE_TANK) ? 1 : 0;
            canHealers += (candidate.AllowedRoles & lfg::PLAYER_ROLE_HEALER) ? 1 : 0;
            canDamage += (candidate.AllowedRoles & lfg::PLAYER_ROLE_DAMAGE) ? 1 : 0;
        }

        uint32 const lockedOut = lockedBand + lockedEra + lockedOther;
        uint32 const passedOver = onlineBots > candidates.size() + lockedOut
            ? onlineBots - uint32(candidates.size()) - lockedOut : 0;

        std::string const shortKey = Trinity::StringFormat("{}/{}", party.size(), partySize);
        if (_shortLogged[dungeonId] != shortKey)
        {
            _shortLogged[dungeonId] = shortKey;
            GroupRowOf("finder", "queue", ObjectGuid::Empty, dungeonId, ObjectGuid::Empty, 0).Str("result", "short")
                .UInt("seated", party.size()).UInt("of", partySize).UInt("candidates", candidates.size())
                .UInt("can_tank", canTanks).UInt("can_heal", canHealers).UInt("can_damage", canDamage)
                .UInt("online", onlineBots).UInt("locked_band", lockedBand).UInt("locked_era", lockedEra)
                .UInt("locked_other", lockedOther).UInt("passed_over", passedOver).Emit();
        }
    }
    else
        _shortLogged.erase(dungeonId);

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
            if (std::map<ObjectGuid, uint8>::const_iterator kept = _queueKeptLogged.find(it->first);
                kept == _queueKeptLogged.end() || kept->second != uint8(stateBefore))
            {
                _queueKeptLogged[it->first] = uint8(stateBefore);
                GroupRow("finder", "queue", bot, dungeonId).Str("result", "kept").Str("lfg_state", LfgStateName(uint8(stateBefore)))
                    .UInt("roles", it->second).Emit();
            }
            // Keep the timeline restore an earlier attempt booked.
            uint32 const kept = _assignment.count(it->first) ? _assignment[it->first].RestoreEraRecordId : 0;
            uint32 const keptSpec = _assignment.count(it->first) ? _assignment[it->first].RestoreSpecId : 0;
            _assignment[it->first] = Assignment{ it->second, dungeonId, true, kept, keptSpec };
            ++it;
            continue;
        }

        // `JoinLfg` on a grouped bot queues its whole group: a seat whose bot joined one since the filter above is given up.
        if (InForeignGroup(bot))
        {
            GroupRow("finder", "queue", bot, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", "joined_group").UInt("group_size", bot->GetGroup()->GetMembersCount()).Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // The era match, the same move the wait fill makes: the
        // finder reads the era gate at the join, so the bot enters the dungeon's era
        // first and goes back when it leaves the finder (`RestoreAfterLfg`).
        uint32 const eraBefore = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
        uint32 eraMoved = 0;
        if (std::map<ObjectGuid, uint32>::const_iterator era = eraToEnter.find(it->first); era != eraToEnter.end())
        {
            bot->SetChromieTime(int32(era->second));
            eraMoved = era->second;
            // The era move is carried on the row the join writes (queued / rejected / locked: `era_from`, `era_to`).

            Optional<lfg::LfgLockInfoData> const lockAfter = targetEntry ? sLFGMgr->GetDungeonLock(it->first, dungeonId) : Optional<lfg::LfgLockInfoData>();
            if (lockAfter)
            {
                bot->SetChromieTime(int32(eraBefore));
                GroupRow("finder", "queue", bot, dungeonId).Str("result", "locked")
                    .Str("lock", LfgLockStatusName(uint32(lockAfter->lockStatus)))
                    .UInt("era_from", eraBefore).UInt("era_to", era->second).Str("era_to_name", EraNameOfRecord(era->second))
                    .UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Emit();
                _refusedUntilMs[it->first] = now + BOT_LFG_REFUSED_BACKOFF_MS;
                _assignment.erase(it->first);
                it = party.erase(it);
                continue;
            }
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
            // A re-join keeps the spec restore an earlier stay booked.
            uint32 const keptSpec = _assignment.count(it->first) ? _assignment[it->first].RestoreSpecId : 0;
            _assignment[it->first] = Assignment{ role, dungeonId, true, eraMoved ? eraBefore : 0, keptSpec };
            _queueKeptLogged[it->first] = uint8(stateAfter);
            {
                BotEvent ev = GroupRow("finder", "queue", bot, dungeonId);
                ev.Str("result", "queued").Str("role", lfg::GetRolesString(role)).UInt("roles", roles)
                    .Str("lfg_state", LfgStateName(uint8(stateAfter))).Str("by_queue", "self_queue")
                    .UInt("spec", uint32(bot->GetPrimarySpecialization()))
                    .Str("spec_name", BotRotationMgr::GetSpecName(uint32(bot->GetPrimarySpecialization())))
                    .Bool("in_spec", (SpecLfgRole(bot) & role) != 0);
                if (eraMoved)
                    ev.UInt("era_from", eraBefore).UInt("era_to", eraMoved).Str("era_to_name", EraNameOfRecord(eraMoved));
                ev.Emit();
            }
            ++it;
            continue;
        }

        // `JoinLfg` refuses silently, so the gate is read back from the finder's own
        // lock map. The candidate filter above already drops the bots that map
        // refuses, so reaching this line means a gate it does not carry (a deserter
        // aura, a battleground queue, a random category with no members) - but saying
        // which one the map *does* name keeps a race between filter and join from
        // reading as a mystery.
        std::string gate = "no gate of the finder's lock map is set for it (a deserter/cooldown aura, a battleground "
            "queue, or the join's own bookkeeping)";
        if (targetEntry)
        {
            if (Optional<lfg::LfgLockInfoData> const locked = sLFGMgr->GetDungeonLock(it->first, dungeonId))
                gate = Trinity::StringFormat("{} - it was drafted anyway because the lock map did not have it at the "
                    "candidate filter's read (a race, or a gate the map carries only after a state change)",
                    LfgLockDetailReason(bot, targetExpansion ? uint32(*targetExpansion) : 0, locked->lockStatus));
        }

        {
            BotEvent ev = GroupRow("finder", "queue", bot, dungeonId);
            ev.Str("result", "rejected").UInt("roles", roles).Str("lfg_state", LfgStateName(uint8(stateAfter))).Str("gate", gate)
                .UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Str("by_queue", "self_queue");
            if (eraMoved)
                ev.UInt("era_from", eraBefore).UInt("era_to", eraMoved);
            ev.Emit();
        }
        if (eraMoved)
            bot->SetChromieTime(int32(eraBefore));
        _refusedUntilMs[it->first] = now + BOT_LFG_REFUSED_BACKOFF_MS;
        _assignment.erase(it->first);
        it = party.erase(it);
    }
}

void BotLfgMgr::RefillShortDungeonRuns(uint32 dungeonId, uint32 groupSize, uint32 now)
{
    PartyComposition const composition = CompositionOf(dungeonId);
    std::set<ObjectGuid> seen;
    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
    {
        if (!entry.second.SelfQueue || entry.second.DungeonId != dungeonId)
            continue;

        Player* member = ObjectAccessor::FindConnectedPlayer(entry.first);
        Group* group = member ? member->GetGroup() : nullptr;
        if (!group || !group->isLFGGroup())
            continue;

        ObjectGuid const gguid = group->GetGUID();
        if (!seen.insert(gguid).second)
            continue;

        if (group->GetMembersCount() >= groupSize || sLFGMgr->GetState(gguid) != lfg::LFG_STATE_DUNGEON
            || sLFGMgr->GetDungeon(gguid, true) != dungeonId)
            continue;

        if (std::map<ObjectGuid, uint32>::const_iterator back = _refillBackoffMs.find(gguid);
            back != _refillBackoffMs.end() && now < back->second)
            continue;

        // Every member is a bot this process drives, and the group's own state is the dungeon's.
        std::vector<ObjectGuid> bots;
        bool allBots = true;
        uint32 tanks = 0, healers = 0, damage = 0;
        // The member slots, not the online references: a member without a session (an offline real player) is
        // in the slots only, and a party holding one is not an all-bot run.
        if (sBotMgr->IsDrivenBot(group->GetLeaderGUID()))
            bots.push_back(group->GetLeaderGUID());
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (!sBotMgr->IsDrivenBot(slot.guid))
            {
                allBots = false;
                break;
            }
            if (bots.empty() || bots.front() != slot.guid)
                bots.push_back(slot.guid);
            CountDeclaredRole(GetRole(slot.guid), tanks, healers, damage);
        }
        if (!allBots || bots.empty())
            continue;

        uint32 const missTanks = composition.Tanks > tanks ? composition.Tanks - tanks : 0;
        uint32 const missHealers = composition.Healers > healers ? composition.Healers - healers : 0;
        uint32 const missDamage = composition.Damage > damage ? composition.Damage - damage : 0;

        char const* result = "requeued";
        uint32 backoffS = 0;
        if (BotInstanceController::IsRunEnding(gguid))
        {
            result = "skipped_ending";
            _refillBackoffMs[gguid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
            backoffS = BOT_LFG_REFUSED_BACKOFF_MS / 1000;
        }
        else if (!RequeueDungeonRun(group, dungeonId, bots))
        {
            result = "refused";
            _refillBackoffMs[gguid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
            backoffS = BOT_LFG_REFUSED_BACKOFF_MS / 1000;
        }

        GroupRowOf("finder", "refill", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("result", result).UInt("members", group->GetMembersCount()).UInt("of", groupSize)
            .UInt("missing_tanks", missTanks).UInt("missing_healers", missHealers).UInt("missing_damage", missDamage)
            .UInt("backoff_s", backoffS).Emit();
    }
}

void BotLfgMgr::UpdateFinderJanitor()
{
    uint32 const now = getMSTime();
    if (_nextJanitorSweepMs && now < _nextJanitorSweepMs)
        return;

    _nextJanitorSweepMs = now + BOT_LFG_HUMAN_SWEEP_INTERVAL_MS;

    // The runs a restart resurrected, which no session was ever seen in: the
    // finder would match a waiting player into one of them while its
    // bots stand inside the run's map holding a claim nothing clears.
    // This is *not* a queueing decision, so it runs before the
    // `Bot.Dungeon.Enabled` gate: with the queueing half off, nothing else in
    // this layer runs, and a run whose human never came back pinned its bots and
    // the finder for as long as the flag stayed off - the shape the live stack
    // shows (in-dungeon bots, zero instance runs, no sweep line).
    CheckResurrectedLfgRuns();
}

void BotLfgMgr::UpdateHumanQueues()
{
    uint32 const now = getMSTime();
    if (_nextHumanSweepMs && now < _nextHumanSweepMs)
        return;

    _nextHumanSweepMs = now + BOT_LFG_HUMAN_SWEEP_INTERVAL_MS;

    // A wait that is over first - the bot side of it has to leave the queue.
    ReleaseResolvedFills();

    // A bot that is no longer in the finder stops covering a slot:
    // without this a party one member short reads as already filled, and the
    // refill the client offers plans nothing.
    PruneStaleAssignments();

    // A bot the release forgot when it entered its group, whose group has since
    // dissolved while the finder handed its queue entry back: nothing owns that
    // entry any more, and its assignment alone would keep counting it as covering
    // a wait's roles. Runs after the two above so it sees the fills and
    // assignments they have just settled.
    ReleaseUnheldQueueEntries();

    // The runs of real players, and the ones that just lost their human: the
    // config decides whether the bots left in the run re-queue or leave it.
    CheckHumanDungeonRuns();

    // ... and any bot already parked inside an instance with no run at all (the
    // residue the roll-outs above, or a hand-removed group, leave behind).
    CheckBotsLeftInInstances();

    // The bots being created for waits: one step per sweep each,
    // never per bot and never blocking - a character creation's two database commits
    // are polled here, and a bot that becomes ready in this pass has its wait's retry
    // gate opened so the session loop below seats it in the same pass.
    ProcessGenerations();

    // ... and tell the pool which bots a wait holds, so `Bot.AutoLogin.Max` does not
    // log out the seat it just created. Runs after the step above
    // so a request that finished with this pass is already released.
    SyncPoolHolds();

    SessionMap const& sessions = sWorld->GetAllSessions();
    for (SessionMap::const_iterator it = sessions.begin(); it != sessions.end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld())
            continue;

        // The same re-validation the bot watchdog does, for a real player: a
        // dungeon claim the core's own `inLfgDungeonMap` test contradicts and
        // that no LFG group backs is cleared.
        CheckStuckHumanState(human);

        // The one state this layer reacts to: a real player waiting in the finder.
        // A role check, a proposal or a dungeon needs no filler (the finder has
        // already grouped them), and NONE means they are not using it at all.
        if (sLFGMgr->GetState(human->GetGUID()) != lfg::LFG_STATE_QUEUED)
            continue;

        HumanFill& fill = _fills[human->GetGUID()];
        if (fill.HumanName.empty())        // kept for the release log once the session is gone
            fill.HumanName = human->GetName();
        if (fill.NextAttemptMs && now < fill.NextAttemptMs)
            continue;

        fill.NextAttemptMs = now + BOT_LFG_HUMAN_RETRY_MS;
        FillPlayer(human);
    }
}

void BotLfgMgr::ReleaseResolvedFills()
{
    for (std::map<ObjectGuid, HumanFill>::iterator it = _fills.begin(); it != _fills.end();)
    {
        ObjectGuid const humanGuid = it->first;
        HumanFill& fill = it->second;

        // "Is the wait still there?" is a question about the *finder's own record
        // of it*, re-asked every sweep - not about the instantaneous per-player
        // state, and never about a snapshot of one past instant.
        //
        // `LFG_STATE_QUEUED` is only the state a wait *rests* in. The finder takes
        // the player out of it for every step it takes on the wait (a rolecheck, a
        // join proposal) and hands the entry back afterwards, and a proposal that
        // fails has that entry re-added to the queue for both the player and the
        // bots this fill seated. Reading only `LFG_STATE_QUEUED`, once per 2 s
        // sweep, therefore answers "the wait is over" for a wait the finder is very
        // much still holding: a sweep that lands inside that window pulls out the
        // bots the fill just seated (`Bot 'Nolen' left the dungeon 1 queue: the
        // wait of 'Amelia' it filled is over` / `The dungeon 1 wait of 'Amelia' is
        // over (now none, was none); its fill is released`).
        // The queue entry is the finder's durable form of the wait - it
        // survives a handshake and it is what the waiting client's window rides on -
        // so it is part of the test.
        //
        // A cancel, a disconnect, a relog and a resolution into a group all drop
        // *both* the state and the entry, so they still read as "over": leave,
        // cancel, dungeon start. The bot filter is *not* repeated here on purpose:
        // `.bots dungeon fill <botname>` is the documented way to exercise this half
        // with no client in the stack, and a fill it made would otherwise be torn
        // down one sweep later, before the finder could match it.
        Player* human = ObjectAccessor::FindConnectedPlayer(humanGuid);
        bool const present = human && human->IsInWorld() && human->GetSession();
        lfg::LfgState const stateNow = sLFGMgr->GetState(humanGuid);
        bool const inHandshake = stateNow == lfg::LFG_STATE_PROPOSAL || stateNow == lfg::LFG_STATE_ROLECHECK;
        bool const heldByFinder = !sLFGMgr->GetQueuedRoles(humanGuid).empty();
        bool const waiting = present && (stateNow == lfg::LFG_STATE_QUEUED || inHandshake || heldByFinder);
        if (waiting)
        {
            fill.WaitOver = false;      // the wait came back (a re-queue); it is live again
            ++it;
            continue;
        }

        std::string const who = fill.HumanName.empty()
            ? (human ? human->GetName() : humanGuid.ToString())
            : fill.HumanName;

        bool const waitJustEnded = !fill.WaitOver;
        if (waitJustEnded)
        {
            // The wait is over, so nothing about it is worth remembering: a slot whose
            // generated bot was never seated is not a block for the *next* wait this
            // player queues (the seat it was short of is re-planned from scratch).
            _generationGaveUp.erase(humanGuid);
            _reuseTried.erase(humanGuid);
            fill.WaitOver = true;
            fill.WaitEndStateNow = uint8(sLFGMgr->GetState(humanGuid));
            fill.WaitEndStateWas = uint8(sLFGMgr->GetOldState(humanGuid));
        }

        // Leaving `LFG_STATE_QUEUED` means one of two very different things, and
        // the release has to tell them apart - two live runs made that visible:
        //
        //   * the wait is still *in the finder's hands*: `LFG_STATE_PROPOSAL` /
        //     `LFG_STATE_ROLECHECK`, or the finder still holds its queue entry
        //     while it re-forms a handshake (it re-adds both the waiting player and
        //     the bots this fill seated whenever a proposal fails or is declined).
        //     Then the bots of this fill are the party that wait is being built out
        //     of. Releasing them there is what read as `Bot 'X' left the dungeon 1
        //     queue` for the whole fill, seconds after they had been seated, while
        //     the player was still in the finder's window - the wait came straight
        //     back and had to be filled from scratch.
        //   * the wait ended *without* the finder (`LFG_STATE_NONE` and no queue
        //     entry, or its player gone from the world): a cancel, a disconnect, a
        //     logout, a relog, or the wait resolving into the group/dungeon. Then
        //     the wait cannot come back, and whatever this fill queued is waiting
        //     on its own - exactly what this sweep exists to release.
        //
        // A bot this fill seated is kept for as long as the finder still holds the
        // wait it was seated for (`inHandshake` / `heldByFinder`, from the test
        // above): the finder then owns it and hands it back to `LFG_STATE_QUEUED`
        // whenever a proposal has to be re-formed, and pulling it out there is what
        // read as the fill releasing its own wait.
        //
        // The decision is not read off a snapshot of the instant the wait first left
        // `LFG_STATE_QUEUED`: the finder only lends that state, so (a) a wait taken into a
        // handshake and handed back *between two sweeps* would be released instead of kept,
        // and (b) a snapshot that said `LFG_STATE_PROPOSAL` would keep a bot seated for a
        // wait whose player had long left the finder, the leak this sweep exists to prevent.
        // The wait's liveness is re-asked of the finder here, every sweep.
        bool const keepPlaced = inHandshake || heldByFinder;

        // The bots may still be mid-handshake: a join proposal (the common case -
        // the human's client is the one that has to answer it, and if it never
        // does the proposal expires back to QUEUED) or a role check. Those are not
        // releasable yet, but they are also not forgotten, or the fill would leave
        // exactly the entries behind: bots handed back to the
        // queue with nothing left that knows whose wait they were filling.
        for (std::map<ObjectGuid, HumanFill::FillBot>::iterator bot = fill.Bots.begin(); bot != fill.Bots.end();)
        {
            Player* botPlayer = ObjectAccessor::FindConnectedPlayer(bot->first);
            if (!botPlayer || !botPlayer->IsInWorld())
            {
                bot = fill.Bots.erase(bot);         // offline: nothing is queued for it
                continue;
            }

            lfg::LfgState const state = sLFGMgr->GetState(bot->first);
            bool const inGroup = botPlayer->GetGroup() != nullptr;

            // Mid-handshake. Seeing it here is also what marks the bot *placed*:
            // this is the handshake the wait went into and the bot is in it. The
            // group pointer cannot answer that on its own - accepting a proposal
            // does not create the group, the group appears when the proposal
            // resolves, so a bot that has just answered is still `QUEUED` with no
            // group and reads exactly like a leftover.
            if (!inGroup && (state == lfg::LFG_STATE_PROPOSAL || state == lfg::LFG_STATE_ROLECHECK))
            {
                bot->second.Placed = true;
                ++bot;                              // mid-handshake: retry on the next sweep
                continue;
            }

            // In the group the wait resolved into, or in the dungeon it resolved
            // to: the fill is over, its job is done, and the group is the point.
            // Never `LeaveLfg` one of these - a release firing again while the wait
            // is already `LFG_STATE_DUNGEON` must not touch the formed group.
            if (inGroup || state == lfg::LFG_STATE_DUNGEON || state == lfg::LFG_STATE_FINISHED_DUNGEON)
            {
                GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "kept").Str("why", "wait_resolved")
                    .Str("wait_of", who).Str("lfg_state", LfgStateName(uint8(state))).Emit();
                bot = fill.Bots.erase(bot);
                continue;
            }

            // What is left is a bot waiting in the finder with no group, and that
            // one shape has two meanings. The finder's own record of the wait
            // (`keepPlaced`, re-read above) and the fill's record of the bot tell
            // them apart:
            if (state == lfg::LFG_STATE_QUEUED)
            {
                if (keepPlaced && bot->second.Placed)
                {
                    // A bot this fill seated, handed back to the queue by a
                    // handshake the finder is still running for this wait. The
                    // finder owns it now, so the fill neither releases it nor
                    // forgets it: it keeps it queued *and* keeps it in the fill, so
                    // the wait coming back is filled by the same bots instead of new
                    // ones.
                    if (!bot->second.KeptLogged)
                    {
                        bot->second.KeptLogged = true;
                        GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "kept").Str("why", "wait_held_by_finder")
                            .Str("wait_of", who).Str("lfg_state", LfgStateName(uint8(stateNow))).Bool("entry_held", heldByFinder).Emit();
                    }
                    ++bot;
                    continue;
                }

                // Genuinely waiting on its own: the wait is over without it - the
                // player cancelled, disconnected or relogged, or the group formed
                // without it. That is the case `LeaveLfg` exists for.
                //
                // It is also the moment a timeline the fill moved goes back: a bot
                // in the finder is never re-validated, so the era is put back only
                // as the bot leaves it - never while it waits (which is why the
                // "kept" branch above does not touch it either).
                sLFGMgr->LeaveLfg(bot->first);
                RestoreAfterLfg(botPlayer, bot->first, Trinity::StringFormat("the wait of '{}' it filled is over", who));
                _assignment.erase(bot->first);
                GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "left").Str("why", "wait_over")
                    .Str("wait_of", who).Emit();
            }

            bot = fill.Bots.erase(bot);
        }

        // The fill is dropped only once every bot it queued is accounted for, so
        // the sweep above can still release one that comes back to the queue after
        // a failed handshake - or leave it queued, for as long as the finder still
        // holds the wait it was seated for (`keepPlaced`). In that second case the
        // fill stays alive with the bot in it, which is also what makes the wait
        // coming back reuse the same bots. Until then the wait's end is said once,
        // with the state it ended in (`WaitEndStateNow`/`Was`, snapshotted when the
        // end was first seen, because by the time the handshake resolves the
        // player's state has moved on) - that snapshot is the *message*'s, never
        // the release decision's.
        if (fill.Bots.empty())
        {
            uint32 const targetDungeonId = fill.TargetDungeonId;
            uint8 const stateNow = fill.WaitEndStateNow;
            uint8 const stateWas = fill.WaitEndStateWas;
            it = _fills.erase(it);

            GroupRowOf("finder", "queue", ObjectGuid::Empty, targetDungeonId, ObjectGuid::Empty, 0).Str("result", "left")
                .Str("why", "wait_over_released").Str("wait_of", who).Str("lfg_state", LfgStateName(stateNow))
                .Str("lfg_state_was", LfgStateName(stateWas)).Emit();
        }
        else
        {
            if (waitJustEnded)
                GroupRowOf("finder", "queue", ObjectGuid::Empty, fill.TargetDungeonId, ObjectGuid::Empty, 0).Str("result", "kept")
                    .Str("why", "wait_over_bots_held").Str("wait_of", who).Str("lfg_state", LfgStateName(fill.WaitEndStateNow))
                    .Str("lfg_state_was", LfgStateName(fill.WaitEndStateWas)).UInt("bots", fill.Bots.size()).Emit();
            ++it;
        }
    }
}

void BotLfgMgr::ReleaseUnheldQueueEntries()
{
    // A bot's queue entry is only meaningful while a wait can still be matched with
    // it. `ReleaseResolvedFills` erases a bot from its fill the moment it is in the
    // group or the dungeon ("the group is the point"), and when that group later
    // dissolves the finder hands the bot its queue entry back (a failed or declined
    // proposal re-adds every member) - nothing owns the entry any more. It then sits
    // queued for a dungeon nobody waits for, and the fill bookkeeping keeps counting
    // it as covering a wait's roles off its assignment alone (`PlanFill` reads
    // `_assignment`), so the wait it appears to complete never forms.
    //
    // "Live wait" is read from the finder's own records, once per sweep:
    //   * every real player session holding a queue entry (`GetQueuedDungeons` is
    //     the finder's durable form of a wait - it survives the handshake the state
    //     does not, the same test `ReleaseResolvedFills` rests on);
    //   * the waits this manager is filling, by their entry *and* their target (a
    //     bot stand-in - `.bots dungeon fill <botname>` - is not a real session, so
    //     its wait is invisible to the loop above; the target also covers the
    //     instant the finder has re-added a failed proposal's members);
    //   * `Bot.Dungeon.DungeonId`, the dungeon the `QueueWithoutPlayer` half queues
    //     for on its own.
    lfg::LfgDungeonSet live;
    for (SessionMap::const_iterator it = sWorld->GetAllSessions().begin(); it != sWorld->GetAllSessions().end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld() || sLFGMgr->GetState(human->GetGUID()) == lfg::LFG_STATE_NONE)
            continue;

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(human->GetGUID());
        live.insert(queued.begin(), queued.end());
    }

    for (std::pair<ObjectGuid const, HumanFill> const& fill : _fills)
    {
        if (fill.second.TargetDungeonId)
            live.insert(fill.second.TargetDungeonId);

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(fill.first);
        live.insert(queued.begin(), queued.end());
    }

    // The raiding queue's wings are self-queue entries as well.
    std::vector<uint32> configuredIds = sBotConfig->Dungeon.DungeonIds;
    for (uint32 raidId : RaidQueueDungeonIds())
        if (std::ranges::find(configuredIds, raidId) == configuredIds.end())
            configuredIds.push_back(raidId);
    live.insert(configuredIds.begin(), configuredIds.end());

    for (std::map<ObjectGuid, Assignment>::iterator it = _assignment.begin(); it != _assignment.end();)
    {
        ObjectGuid const guid = it->first;
        Assignment& assignment = it->second;
        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);

        // An offline bot belongs to `PruneStaleAssignments`, and a bot past the
        // resting queue state is not a leftover: it is mid-handshake (the finder,
        // and with it the fill, still owns it) or it is in the group/dungeon the
        // wait resolved into. A bot in a group is never touched, whichever half
        // queued it.
        if (!bot || !bot->IsInWorld() || bot->GetGroup()
            || sLFGMgr->GetState(guid) != lfg::LFG_STATE_QUEUED)
        {
            ++it;
            continue;
        }

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(guid);

        // Two entries need no intersection test against `live`: a bot that is
        // itself the wait this manager is filling (a stand-in holds the wait the
        // fill exists for), and the `QueueWithoutPlayer` party, which owns its own
        // entry and is released only once the dungeon it is configured for is gone
        // (`DungeonId` 0 - `QueueParty` then queues nothing - or moved off it).
        bool keep;
        if (_fills.find(guid) != _fills.end())
            keep = true;
        else if (assignment.SelfQueue)
            {
            keep = false;
            for (uint32 id : configuredIds)
                if (queued.find(id) != queued.end())
                    keep = true;
        }
        else
        {
            keep = false;
            for (uint32 dungeonId : queued)
                if (live.find(dungeonId) != live.end())
                {
                    keep = true;
                    break;
                }
        }

        if (keep)
        {
            // Named once per bot per dungeon, not once per sweep: `QueueParty`
            // rewrites the assignment (and so any flag on it) on every attempt.
            std::map<ObjectGuid, uint32>::iterator logged = _waitKeptLogged.find(guid);
            if (logged == _waitKeptLogged.end() || logged->second != assignment.DungeonId)
            {
                _waitKeptLogged[guid] = assignment.DungeonId;
                GroupRow("finder", "queue", bot, assignment.DungeonId).Str("result", "kept").Str("why", "entry_in_live_wait").Emit();
            }
            ++it;
            continue;
        }

        // Its entry matches no wait anybody holds. Say which dungeon once and take
        // it out of the finder: it could only ever be matched into a run nobody
        // queued for, and its assignment would keep counting it as covering a
        // wait's roles. The era restore reads the assignment, so it runs before the
        // erase.
        std::string entries;
        for (uint32 dungeonId : queued)
        {
            if (!entries.empty())
                entries.append(", ");
            entries.append(Trinity::StringFormat("{}", dungeonId));
        }
        if (entries.empty())
            entries = Trinity::StringFormat("{}", assignment.DungeonId);

        RestoreAfterLfg(bot, guid, "its queue entry intersects no live wait");
        sLFGMgr->LeaveLfg(guid);
        GroupRow("finder", "queue", bot, assignment.DungeonId).Str("result", "left").Str("why", "entry_in_no_live_wait")
            .Str("entries", entries).Emit();
        _waitKeptLogged.erase(guid);
        _assignment.erase(it++);
    }

    // A bot that left `_assignment` some other way (a logout, `PruneStaleAssignments`)
    // leaves no keep marker behind, so a later, genuine keep of the same guid and
    // dungeon is named again instead of being silently suppressed.
    for (std::map<ObjectGuid, uint32>::iterator it = _waitKeptLogged.begin(); it != _waitKeptLogged.end();)
    {
        if (_assignment.find(it->first) == _assignment.end())
            it = _waitKeptLogged.erase(it);
        else
            ++it;
    }
}
