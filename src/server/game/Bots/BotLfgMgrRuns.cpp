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

// BotLfgMgr: the runs a finder group stands in, from a stuck state to their end.

#include "BotLfgMgr.h"
#include "BotConfig.h"
#include "BotInstanceController.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotGroupStuckMgr.h"
#include "BotLfgMgrInternal.h"
#include "BotMgr.h"
#include "BotPoolMgr.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

using namespace BotLfgDetail;

void BotLfgMgr::CheckStuckDungeonState(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    uint8 const state = uint8(sLFGMgr->GetState(guid));

    // Only the two states that claim the bot is inside a run of the finder's making.
    // Every other state is transient by construction (the finder hands a queued bot
    // back after each handshake), so nothing about it can go stale here.
    if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
    {
        _staleDungeonSinceMs.erase(guid);
        return;
    }

    // The core's own test for "the map this bot stands on *is* the run's dungeon" -
    // the question `LFGPlayerScript::OnMapChanged` asks, answered from the LFG
    // group's own dungeon record (map and difficulty). A bot with no group cannot
    // pass it: a run is a group, and a member the core rolled out of one has no
    // business holding its state.
    Map const* map = bot->GetMap();
    Group* group = bot->GetGroup();
    // and the instance on that map is the group's own - a bot standing in a leftover
    // instance of the run's map (an earlier run's, a solo entry) is not in the run: the core refuses it
    // that instance (`Player::CheckInstanceValidity`), and its return below moves it into the group's.
    if (group && map && sLFGMgr->inLfgDungeonMap(guid, map->GetId(), map->GetDifficultyID())
        && sLFGMgr->IsInGroupRunInstance(bot, group))
    {
        _staleDungeonSinceMs.erase(guid);
        return;
    }

    uint32 const stuckSeconds = uint32(std::clamp<int32>(sBotConfig->Dungeon.StuckSeconds, 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;
    uint32 const now = getMSTime();

    // `LFGMgr::MakeNewGroup` writes the DUNGEON state a moment *before* the teleport
    // lands (`LFGMgr::TeleportPlayer`), so the contradiction is legitimate for a
    // short window. A state `GroupMgr::LoadGroups` resurrected from a persisted
    // `lfg_data` row never resolves at all; only a contradiction that outlives the
    // grace window is called stale.
    std::map<ObjectGuid, uint32>::iterator since = _staleDungeonSinceMs.find(guid);
    if (since == _staleDungeonSinceMs.end())
    {
        _staleDungeonSinceMs[guid] = now;
        GroupRow("finder", "stale", bot, sLFGMgr->GetDungeon(sLFGMgr->GetGroup(guid), true)).Str("result", "watching")
            .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", map ? map->GetId() : 0)
            .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }

    if (getMSTimeDiff(since->second, now) < graceMs)
        return;

    uint32 const mapId = map ? map->GetId() : 0;
    uint32 const dungeonId = sLFGMgr->GetDungeon(group ? group->GetGUID() : ObjectGuid::Empty, true);

    // The groups this manager may dissolve are the ones the finder itself formed out
    // of bots (an LFG group) whose every member is a bot this process drives. A group
    // with a real player in it - or one that is not an LFG group at all - is not the
    // manager's to break: only this bot's own claim is cleared there.
    bool const botOnlyLfgGroup = group && group->isLFGGroup()
        && std::all_of(group->GetMemberSlots().begin(), group->GetMemberSlots().end(),
            [](Group::MemberSlot const& member) { return sBotMgr->IsDrivenBot(member.guid); });

    _staleDungeonSinceMs.erase(guid);

    // The claim is stale for *this* bot only while another member still stands on
    // the run's dungeon map - the run is live and the group is not this manager's to break.
    // The off-map member goes back in the way a player does, through the finder's own
    // teleport into the dungeon (what the client's "teleport into dungeon" sends), once per
    // run (per LFG group): a return that lands in an instance the core does not accept for
    // the bot (a member's leftover instance, `LFGMgr::TeleportPlayer` copies its id) ends in
    // the homebind ejection, and a second return would only repeat it. A member that cannot
    // go back (dead, refused, already sent back once in this run) leaves the run on its own
    // below, and the others keep their run.
    std::string const liveMember = group && group->isLFGGroup() ? MemberOnRunMap(group, guid) : std::string();
    if (!liveMember.empty())
    {
        char const* why = nullptr;
        if (!bot->IsAlive())
            why = "dead";
        else if (std::map<ObjectGuid, ObjectGuid>::const_iterator tried = _staleReturnTried.find(guid);
            tried != _staleReturnTried.end() && tried->second == group->GetGUID())
            why = "return_failed";
        else if (bot->GetTeleportState() != TeleportState::NotTeleporting)
            why = "teleport_pending";
        else if (RunEncounterInProgress(group, guid))
        {
            // The core refuses a zone-in while the instance's encounter is in progress
            // (TRANSFER_ABORT_ZONE_IN_COMBAT) and rolls a refused bot out of its group; a
            // player waits the fight out and presses the eye again, and so does this.
            _staleDungeonSinceMs[guid] = now;
            GroupRow("finder", "stale", bot, dungeonId).Str("result", "deferred").Str("why", "encounter_in_progress")
                .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", mapId).Str("member_inside", liveMember)
                .UInt("members", uint32(group->GetMembersCount())).UInt("stuck_seconds", stuckSeconds).Emit();
            return;
        }
        else
        {
            _staleReturnTried[guid] = group->GetGUID();
            sLFGMgr->TeleportPlayer(bot, false);
            if (bot->IsBeingTeleportedFar() || bot->GetTeleportState() != TeleportState::NotTeleporting)
            {
                GroupRow("finder", "stale", bot, dungeonId).Str("result", "returned").Str("lfg_state", LfgStateNameText(state))
                    .UInt("on_map", mapId).UInt("members", uint32(group->GetMembersCount())).Str("member_inside", liveMember)
                    .UInt("stuck_seconds", stuckSeconds).Emit();
                return;
            }
            why = "refused";

            // The finder's refusal rolls a bot out of its group (`LFGMgr::TeleportPlayer`): what is left
            // of its claim is the core's, already cleared.
            group = bot->GetGroup();
            if (!group || uint8(sLFGMgr->GetState(guid)) != state)
            {
                _staleReturnTried.erase(guid);
                RestoreAfterLfg(bot, guid, "its return into a live run was refused");
                _assignment.erase(guid);
                GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("why", why)
                    .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", mapId).Str("member_inside", liveMember)
                    .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
                return;
            }
        }

        _staleReturnTried.erase(guid);
        sLFGMgr->LeaveLfg(guid);
        RestoreAfterLfg(bot, guid, "it could not return into its live run");
        _assignment.erase(guid);
        GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("why", why).Str("lfg_state", LfgStateNameText(state))
            .UInt("on_map", mapId).Str("member_inside", liveMember)
            .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }
    _staleReturnTried.erase(guid);

    if (botOnlyLfgGroup)
    {
        std::vector<ObjectGuid> members;
        members.reserve(group->GetMemberSlots().size());
        for (Group::MemberSlot const& member : group->GetMemberSlots())
            members.push_back(member.guid);

        uint32 const memberCount = uint32(members.size());
        uint32 const dbStoreId = group->GetDbStoreId();

        GroupRow("finder", "stale", bot, dungeonId).Str("result", "disbanded").Str("lfg_state", LfgStateNameText(state))
            .UInt("on_map", mapId).UInt("members", memberCount).UInt("store_id", dbStoreId).UInt("stuck_seconds", stuckSeconds).Emit();

        // The core's own teardown: `OnDisband` -> `LFGMgr::RemoveGroupData` clears every
        // member's LFG state and the `groups` / `group_member` / `lfg_data` rows with it.
        group->Disband();

        for (ObjectGuid member : members)
        {
            // A timeline a wait fill moved goes back before the assignment that
            // carries the record is dropped: a bot left in the dungeon's era would
            // look like an operator's explicit choice and could never be matched
            // again (the same reason `StopBot` restores). On this path a party that ends up on the mainland
            // with a stale claim would otherwise lose its moved timelines.
            RestoreAfterLfg(ObjectAccessor::FindConnectedPlayer(member), member,
                "its stale LFG group was disbanded");
            _assignment.erase(member);
            _staleDungeonSinceMs.erase(member);

            // A member of the dissolved run may still be booked as one of a wait's
            // fill bots; the group it was placed in is gone, so the fill must not
            // claim it any more (and the release must not log a leave for it).
            for (std::map<ObjectGuid, HumanFill>::iterator fill = _fills.begin(); fill != _fills.end(); ++fill)
                fill->second.Bots.erase(member);
        }
        return;
    }

    sLFGMgr->LeaveLfg(guid);
    RestoreAfterLfg(bot, guid, "its stale dungeon claim was cleared");
    _assignment.erase(guid);
    GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("lfg_state", LfgStateNameText(state))
        .UInt("on_map", mapId).UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
}

std::string BotLfgMgr::MemberOnRunMap(Group const* group, ObjectGuid except) const
{
    // World thread (`WorldTick`): the members' maps are not being updated under this read.
    for (Group::MemberSlot const& slot : group->GetMemberSlots())
    {
        if (slot.guid == except)
            continue;

        // An offline or unloaded member counts as off the map.
        Player* const member = ObjectAccessor::FindConnectedPlayer(slot.guid);
        if (!member || !member->IsInWorld())
            continue;

        // Inside the run is the group's own instance on the run's map, not a leftover one.
        Map const* const memberMap = member->GetMap();
        if (memberMap && sLFGMgr->inLfgDungeonMap(slot.guid, memberMap->GetId(), memberMap->GetDifficultyID())
            && sLFGMgr->IsInGroupRunInstance(member, group))
            return member->GetName();
    }

    return std::string();
}

bool BotLfgMgr::RunEncounterInProgress(Group const* group, ObjectGuid except) const
{
    for (Group::MemberSlot const& slot : group->GetMemberSlots())
    {
        if (slot.guid == except)
            continue;

        Player* const member = ObjectAccessor::FindConnectedPlayer(slot.guid);
        if (!member || !member->IsInWorld())
            continue;

        Map* const memberMap = member->GetMap();
        if (!memberMap || !sLFGMgr->inLfgDungeonMap(slot.guid, memberMap->GetId(), memberMap->GetDifficultyID())
            || !sLFGMgr->IsInGroupRunInstance(member, group))
            continue;

        InstanceMap* const instance = memberMap->ToInstanceMap();
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
        if (script && script->IsEncounterInProgress())
            return true;
    }

    return false;
}

bool BotLfgMgr::CandidateLevelFits(Player const* bot, Player const* human, uint32 dungeonId, std::string& why) const
{
    return LevelFitsDungeonAndHuman(bot->GetLevel(), bot->m_playerData->CtrOptions->ConditionalFlags,
        human->GetLevel(), dungeonId, why);
}

void BotLfgMgr::CheckStuckHumanState(Player* human)
{
    ObjectGuid const guid = human->GetGUID();
    uint8 const state = uint8(sLFGMgr->GetState(guid));

    // Only the two states that claim the player is inside a run of the finder's
    // making. Every other state is transient by construction.
    if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
    {
        _staleHumanDungeonSinceMs.erase(guid);
        return;
    }

    // A player still *in* their LFG group keeps a claim the map may not back (they
    // stepped out of the instance to repair, a wing's exit, a summon): that is a
    // live run and none of this manager's business. The claim this clears is the
    // one whose run is gone - no LFG group at all - which the core's own
    // `LFGMgr::inLfgDungeonMap` then answers "not this dungeon" for.
    if (!sLFGMgr->GetGroup(guid).IsEmpty()
        || sLFGMgr->inLfgDungeonMap(guid, human->GetMap()->GetId(), human->GetMap()->GetDifficultyID()))
    {
        _staleHumanDungeonSinceMs.erase(guid);
        return;
    }

    uint32 const stuckSeconds = uint32(std::clamp<int32>(sBotConfig->Dungeon.StuckSeconds, 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;
    uint32 const now = getMSTime();

    std::map<ObjectGuid, uint32>::iterator since = _staleHumanDungeonSinceMs.find(guid);
    if (since == _staleHumanDungeonSinceMs.end())
    {
        _staleHumanDungeonSinceMs[guid] = now;
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        GroupRow("finder", "stale", human, selected.empty() ? 0 : *selected.begin()).Str("result", "watching")
            .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", human->GetMapId()).Bool("player", true)
            .UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }

    if (getMSTimeDiff(since->second, now) < graceMs)
        return;

    _staleHumanDungeonSinceMs.erase(guid);

    bool const hadDeserter = human->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER);
    bool const hadCooldown = human->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
    lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);

    sLFGMgr->LeaveLfg(guid);
    // The auras of that vanished run go with it. They are the *reason* a cleared
    // claim alone would not make the player queueable: `LFGMgr::JoinLfg` refuses a
    // join while the deserter is up (`LFG_JOIN_DESERTER_PLAYER`) or, for a random
    // dungeon, while the cooldown is (`LFG_JOIN_RANDOM_COOLDOWN_PLAYER`) - the
    // hand `.unaura` the live report needed.
    human->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_DESERTER);
    human->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_COOLDOWN);

    GroupRow("finder", "stale", human, selected.empty() ? 0 : *selected.begin()).Str("result", "deserter_removed")
        .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", human->GetMapId()).Bool("player", true)
        .Bool("had_deserter", hadDeserter).Bool("had_cooldown", hadCooldown).UInt("stuck_seconds", stuckSeconds).Emit();
}

void BotLfgMgr::PruneStaleAssignments()
{
    for (std::map<ObjectGuid, Assignment>::iterator it = _assignment.begin(); it != _assignment.end();)
    {
        ObjectGuid const guid = it->first;
        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);

        // The same three questions `RestoreAfterLfg` asks before it puts a
        // timeline back: the finder holds no state for the bot, it is in no group,
        // and its queue entry is gone. A bot in that shape is not queued *for*
        // anything any more, so the slot it was seated in has to read as open
        // again - a departed bot whose assignment survived made a party one member
        // short look already covered ("no bot keeps a wait fill marker for a group
        // it is not in").
        if (bot && sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE && !bot->GetGroup()
            && sLFGMgr->GetQueuedRoles(guid).empty())
        {
            GroupRow("finder", "queue", bot, it->second.DungeonId).Str("result", "left").Str("why", "not_in_finder")
                .Str("assignment", it->second.SelfQueue ? "self_queue" : "wait_fill").Emit();
            // The bot may have been moved into the dungeon's era for a wait whose
            // assignment is being dropped here: the timeline goes back first, or the
            // record that says where to put it is gone with the assignment.
            RestoreAfterLfg(bot, guid, "it is no longer in the finder");
            _assignment.erase(it++);
        }
        else
            ++it;
    }
}

void BotLfgMgr::RegisterStagedGroup(ObjectGuid group, uint32 instanceMap, std::string const& how, bool travel)
{
    if (group.IsEmpty())
        return;
    {
        std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
        _stagedGroups[group] = StagedGroup{ instanceMap, how, travel };
    }
    TC_LOG_INFO("bots", "Staged group {} registered ({}, instance map {}): the all-bot teardown passes over it{}{}", group.ToString(), how,
        instanceMap, instanceMap ? " and its run is driven on that map" : "", travel ? "; its members travel to the entrance and walk in" : "");
}

uint32 BotLfgMgr::GetStagedTravelMap(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
    std::map<ObjectGuid, StagedGroup>::const_iterator it = _stagedGroups.find(group);
    return it == _stagedGroups.end() || !it->second.Travel ? 0 : it->second.InstanceMap;
}

void BotLfgMgr::DropStagedGroup(ObjectGuid group, std::string const& why)
{
    StagedGroup dropped;
    {
        std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
        std::map<ObjectGuid, StagedGroup>::iterator it = _stagedGroups.find(group);
        if (it == _stagedGroups.end())
            return;
        dropped = it->second;
        _stagedGroups.erase(it);
    }
    TC_LOG_INFO("bots", "Staged group {} dropped ({}, instance map {}): {}", group.ToString(), dropped.How, dropped.InstanceMap, why);
}

bool BotLfgMgr::IsStagedGroup(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
    return _stagedGroups.count(group) != 0;
}

uint32 BotLfgMgr::GetStagedInstanceMap(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
    std::map<ObjectGuid, StagedGroup>::const_iterator it = _stagedGroups.find(group);
    return it == _stagedGroups.end() ? 0 : it->second.InstanceMap;
}

void BotLfgMgr::CheckHumanDungeonRuns()
{
    // The stage-formed groups that have disbanded since the last sweep.
    {
        std::vector<ObjectGuid> registered;
        {
            std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
            for (std::pair<ObjectGuid const, StagedGroup> const& entry : _stagedGroups)
                registered.push_back(entry.first);
        }
        for (ObjectGuid const& gguid : registered)
            if (!sGroupMgr->GetGroupByGUID(gguid))
                DropStagedGroup(gguid, "the group disbanded");
    }

    // What is running right now: every real player whose finder state says they
    // are in a dungeon, and the LFG group that holds them. Only the finder's own
    // state counts - a group without it is not a run of the finder's making.
    for (SessionMap::const_iterator it = sWorld->GetAllSessions().begin(); it != sWorld->GetAllSessions().end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld())
            continue;

        ObjectGuid const guid = human->GetGUID();
        ObjectGuid const gguid = sLFGMgr->GetGroup(guid);
        uint8 const state = uint8(sLFGMgr->GetState(guid));
        if (gguid.IsEmpty() || (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON))
            continue;

        HumanDungeonGroup& tracked = _humanDungeonGroups[gguid];
        tracked.HumanGuid = guid;
        tracked.HumanName = human->GetName();
        tracked.DungeonId = sLFGMgr->GetDungeon(gguid, true);
    }

    // The runs that lost the human they were tracked for.
    for (std::map<ObjectGuid, HumanDungeonGroup>::iterator it = _humanDungeonGroups.begin(); it != _humanDungeonGroups.end();)
    {
        ObjectGuid const gguid = it->first;
        HumanDungeonGroup const run = it->second;

        Group* group = sGroupMgr->GetGroupByGUID(gguid);
        if (!group || !group->isLFGGroup())
        {
            it = _humanDungeonGroups.erase(it);
            continue;
        }

        // Membership is what owns a run: `Player::m_group` and the `group_member`
        // row survive a disconnect, so an offline human still owns theirs and
        // nothing here may touch it.
        if (group->IsMember(run.HumanGuid))
        {
            ++it;
            continue;
        }

        std::vector<ObjectGuid> bots;
        bool allBots = true;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
                allBots = false;
        }

        it = _humanDungeonGroups.erase(it);
        if (!allBots || bots.empty())
            continue;

        ResolveHeadlessDungeonRun(group, run.HumanName, run.DungeonId, bots,
            Trinity::StringFormat("the human player '{}' left it", run.HumanName));
    }

    // The stateless half. With `Bot.Dungeon.QueueWithoutPlayer = 0` bots only enter
    // a dungeon to fill a human, so a dungeon run whose members are *all* bots has
    // no human by definition - including a run resurrected from a persisted
    // `lfg_data` row before this process ever saw its human, which is what pins a
    // bot that `CheckStuckDungeonState` cannot free: its claim is backed by the map
    // it is standing on. With `QueueWithoutPlayer = 1` an all-bot run is the
    // self-queue half's normal shape and is left alone.
    if (sBotConfig->Dungeon.QueueWithoutPlayer)
        return;

    std::vector<uint32> const raidIds = RaidQueueDungeonIds();
    std::set<ObjectGuid> handled;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot)
            continue;

        uint8 const state = uint8(sLFGMgr->GetState(info.Guid));
        if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
            continue;

        Group* group = bot->GetGroup();
        if (!group || !group->isLFGGroup() || !handled.insert(group->GetGUID()).second)
            continue;

        // A group a stage file formed is all bots by design.
        if (IsStagedGroup(group->GetGUID()))
            continue;

        // A wing the raiding queue keeps is an all-bot run by design.
        uint32 const runDungeon = sLFGMgr->GetDungeon(group->GetGUID(), true);
        if (std::ranges::find(raidIds, runDungeon) != raidIds.end())
            continue;

        std::vector<ObjectGuid> bots;
        bool allBots = true;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
                allBots = false;
        }

        if (!allBots || bots.empty())
            continue;

        ResolveHeadlessDungeonRun(group, std::string(), sLFGMgr->GetDungeon(group->GetGUID(), true), bots,
            "it holds no human player and Bot.Dungeon.QueueWithoutPlayer = 0 (bots only dungeon to fill a human)");
    }
}

void BotLfgMgr::CheckResurrectedLfgRuns()
{
    uint32 const now = getMSTime();
    uint32 const stuckSeconds = uint32(std::clamp<int32>(sBotConfig->Dungeon.StuckSeconds, 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;

    // Every LFG group a logged-in bot is in, once per sweep. The group a restart
    // resurrected always has bot members this process drives (they are the bots of
    // the abandoned run), and the bots are the only handle on a group that has no
    // player session of its own.
    std::set<ObjectGuid> handled;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot)
            continue;

        Group* group = bot->GetGroup();
        if (!group || !group->isLFGGroup() || !handled.insert(group->GetGUID()).second)
            continue;

        ObjectGuid const gguid = group->GetGUID();
        uint32 const dungeonId = sLFGMgr->GetDungeon(gguid, true);
        uint8 const state = uint8(sLFGMgr->GetState(gguid));

        // A run this process is driving is not an abandoned one, whatever its
        // claim's author. The all-bot self-queue forms its own run (and a reused
        // LFG-group guid can still carry a persisted claim from an earlier
        // process), and a party that pauses to gather for longer than
        // `Bot.Dungeon.StuckSeconds` looks motionless without being abandoned.
        if (BotInstanceController::IsDrivingGroup(gguid))
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        // Only the finder's own record of a run is this sweep's business, and only
        // one in the two states that claim the run exists (a queued group, a role
        // check or a proposal is a live wait). Whether that record came from a
        // persisted `lfg_data` row is deliberately *not* asked: `IsRestoredFromDB`
        // is erased by any later claim write for the group, so a net keyed on it
        // silently passes over the very rows it exists to clean.
        // What the sweep has to know - can this run be live? - is recomputed below
        // from the members themselves (a session in the party, their place on the
        // run's map, and whether they move).
        if (!dungeonId || (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON))
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        uint32 const dungeonMapId = sLFGMgr->GetDungeonMapId(gguid);
        std::vector<ObjectGuid> bots;
        std::map<ObjectGuid, std::array<float, 3>> positions;
        std::string humanName;
        bool humanSession = false;
        bool anyOnDungeonMap = false;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
            {
                if (humanName.empty())
                    humanName = slot.name;

                // A real player *connected* to the party owns the run, wherever
                // they stand: their run - live, or resurrected and about to be
                // rejoined - is `CheckHumanDungeonRuns`' business, not this
                // sweep's. Only a claim whose human never came back (no session
                // for the member at all) is the abandoned one torn down here.
                if (member)
                    humanSession = true;
            }

            if (member)
            {
                positions[slot.guid] = { member->GetPositionX(), member->GetPositionY(), member->GetPositionZ() };
                anyOnDungeonMap = anyOnDungeonMap || (dungeonMapId != 0 && member->GetMapId() == dungeonMapId);
            }
        }

        // A real player's session in the party, or a group with no bot member of
        // this manager's to free (nothing to send out, and nothing this process
        // drives).
        if (humanSession || bots.empty())
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        // The two halves of "this run cannot be live": no member of it stands on
        // the dungeon's map (nobody is *in* the run), or its members are on that map
        // but have stopped moving - the frozen route, where
        // there is no real player to follow and nothing drives them. A run whose
        // bots are still moving is being played and is left alone.
        ResurrectedRun& watch = _resurrectedRuns[gguid];
        bool const moved = std::any_of(watch.Positions.begin(), watch.Positions.end(),
            [&positions](std::pair<ObjectGuid const, std::array<float, 3>> const& before)
            {
                std::map<ObjectGuid, std::array<float, 3>>::const_iterator after = positions.find(before.first);
                return after == positions.end()
                    || std::fabs(after->second[0] - before.second[0]) > 0.5f
                    || std::fabs(after->second[1] - before.second[1]) > 0.5f
                    || std::fabs(after->second[2] - before.second[2]) > 0.5f;
            });

        if (anyOnDungeonMap && moved)
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        if (!watch.SinceMs)
        {
            watch.SinceMs = now;
            GroupRowOf("finder", "stale", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
                .Str("result", "watching").Str("lfg_state", LfgStateNameText(uint8(state))).Str("human", humanName)
                .UInt("bots", bots.size()).Bool("on_map", anyOnDungeonMap).UInt("stuck_seconds", stuckSeconds).Emit();
        }
        watch.Positions = positions;

        if (getMSTimeDiff(watch.SinceMs, now) < graceMs)
            continue;

        _resurrectedRuns.erase(gguid);

        GroupRowOf("run", "end", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("ended_by", "stale").Str("lfg_state", LfgStateNameText(uint8(state))).Str("human", humanName)
            .UInt("bots", bots.size()).Bool("on_map", anyOnDungeonMap).UInt("stuck_seconds", stuckSeconds).Emit();

        LeaveDungeonRun(gguid, bots, "no real player session is in its run");
    }

    // ... and make sure the bots the sweeps above took out of a run are out of its
    // *instance* too (see `SendBotOutOfInstance`): a socket-less bot's teleport
    // lands on its own next tick, and one that logged in where it was saved inside
    // the instance had no entry point to be sent to at all.
    CheckBotsSentOut();
}

void BotLfgMgr::CheckBotsLeftInInstances()
{
    uint32 const now = getMSTime();
    uint32 const stuckSeconds = uint32(std::clamp<int32>(sBotConfig->Dungeon.StuckSeconds, 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;

    std::set<ObjectGuid> parkedNow;

    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        // Parked: on an instance map this process has no run for it on - in no group
        // and in no LFG state. A grouped bot belongs to a run (a human's party, the
        // self-queue's own), and a bot on a world map is where it should be.
        if (!bot->GetMap()->IsDungeon() || bot->GetGroup()
            || sLFGMgr->GetState(info.Guid) != lfg::LFG_STATE_NONE)
        {
            _parkedBots.erase(info.Guid);
            continue;
        }

        parkedNow.insert(info.Guid);

        ParkedBot& watch = _parkedBots[info.Guid];
        std::array<float, 3> const position = { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        // A bot seated in the scene vehicle it summoned itself (26320's Incense Burner summons the Vision of the
        // Past, which holds over Ironclad Cove for its scene; the bot was sent home mid-scene) is driven by that scene.
        // Any other seat keeps the position rule: a broken vehicle or one that never ejects is not a reason to stay.
        Unit const* const seat = bot->GetVehicleBase();
        bool const ownScene = seat && seat->IsSummon() && seat->ToTempSummon()->GetSummonerGUID() == bot->GetGUID();
        // A caster fights where it stands: a fight is not a park.
        bool const moved = watch.SinceMs
            && (ownScene || bot->IsInCombat()
                || std::fabs(position[0] - watch.Position[0]) > 0.5f
                || std::fabs(position[1] - watch.Position[1]) > 0.5f
                || std::fabs(position[2] - watch.Position[2]) > 0.5f);

        if (moved)
        {
            watch.SinceMs = now;                    // something is driving it: watched afresh
            watch.Position = position;
            continue;
        }

        if (!watch.SinceMs)
        {
            watch.SinceMs = now;
            watch.Position = position;
            GroupRow("run", "leave", bot, 0).Str("result", "watching").Str("why", "parked").Str("to", "homebind")
                .UInt("on_map", bot->GetMapId()).UInt("stuck_seconds", stuckSeconds).Emit();

            // Decision 2: the 0296 group-less parked state is a
            // stuck-party source of its own, and this is the one sighting that knows it.
            // One row per map (`stranded_member`/`parked`), counted up by every
            // later parking; the sweep's own logic, grace and teleport are
            // untouched.
            sBotGroupStuckMgr->RecordStrandedMember(bot->GetMapId(), Trinity::StringFormat(
                "inside instance map {} with no group and no LFG state (the 0296 state)", bot->GetMapId()), bot);
            continue;
        }

        watch.Position = position;

        if (getMSTimeDiff(watch.SinceMs, now) < graceMs)
            continue;

        _parkedBots.erase(info.Guid);

        GroupRow("run", "leave", bot, 0).Str("result", "sending").Str("why", "parked").Str("to", "homebind")
            .UInt("on_map", bot->GetMapId()).UInt("stuck_seconds", stuckSeconds).Emit();

        SendBotOutOfInstance(bot, "while parked inside it");
    }

    // Prune bots that are no longer parked (logged out, grouped, out of the
    // instance), so a bot parked a second time starts its wait afresh.
    for (std::map<ObjectGuid, ParkedBot>::iterator it = _parkedBots.begin(); it != _parkedBots.end();)
        if (!parkedNow.count(it->first))
            it = _parkedBots.erase(it);
        else
            ++it;
}

void BotLfgMgr::SendBotOutOfInstance(Player* bot, std::string const& when)
{
    // Remembered whether or not the attempt below can run now: a socket-less bot's
    // far teleport lands on its own tick, and a bot that could not be teleported at
    // the moment its run ended (a teleport still in flight, a map it is not on yet)
    // is retried by `CheckBotsSentOut` until it is off the instance map.
    // The instance it has to leave goes with it, so a retry never takes the bot out of a later run.
    _botsToSendOut[bot->GetGUID()] = { getMSTime(), bot->GetMap() && bot->GetMap()->IsDungeon() ? bot->GetInstanceId() : 0 };

    SendBotOutOfInstanceIfStuck(bot, when);
}

bool BotLfgMgr::SendBotOutOfInstanceIfStuck(Player* bot, std::string const& when)
{
    // Between maps: a far teleport is in flight. That is the core's own way out
    // (`LFGMgr::TeleportPlayer(player, true)`) and a socket-less bot finishes it on
    // its next tick (`BotMgr::AcknowledgeTeleport` drives the suspend-token and
    // world-port handshakes), so there is nothing to start - and it must not be
    // reported as done either, or the caller drops the retry that takes the bot the
    // rest of the way (`CheckBotsSentOut`). A transfer with no state left at all
    // (the state was cleared while it was in flight) is completed here instead:
    // `HandleMoveWorldportAck` is the entry point for both and has no state
    // precondition, but it logs the player out on an invalid destination
    // (`MapManager::IsValidMapCoord` -> `LogoutPlayer`), so that is checked first.
    if (!bot->IsInWorld())
    {
        if (bot->GetTeleportState() != TeleportState::NotTeleporting)
            return false;

        WorldLocation const& dest = bot->GetTeleportDest().Location;
        if (!MapManager::IsValidMapCoord(dest.GetMapId(), dest))
        {
            GroupRow("run", "leave", bot, 0).Str("result", "stranded").Str("why", when).Str("to", "map")
                .UInt("to_map", dest.GetMapId()).Bool("in_world", false).Emit();
            return true;
        }

        GroupRow("run", "leave", bot, 0).Str("result", "completed_transfer").Str("why", when).Str("to", "map")
            .UInt("to_map", dest.GetMapId()).Bool("in_world", false).Emit();
        bot->GetSession()->HandleMoveWorldportAck();
        return false;
    }

    // In the world and not on an instance map: out of the instance, which is the
    // whole question.
    if (!bot->GetMap()->IsDungeon())
        return true;

    // A teleport is already on the way - the roll-out's own way out, its graveyard hop inside the
    // instance, or the run's entry. Starting a second one here aborts the server
    // (`Player::TeleportTo` re-enters `Map::RemovePlayerFromMap` for a player the pending transfer
    // had already dequeued: `Map.cpp:943 ASSERTION FAILED: remove`), and clearing its state would
    // strand the bot wherever that transfer had got to. So it is left to the bot's own tick
    // (`BotMgr::AcknowledgeTeleport`) and this returns false: the retry (`CheckBotsSentOut`) asks
    // again once it has landed - and a transfer that lands the bot back *inside* the instance is
    // answered by this function's own dungeon branch on that pass.
    if (bot->GetTeleportState() != TeleportState::NotTeleporting)
        return false;

    uint32 const mapId = bot->GetMapId();

    // The entry point the member entered the run through is the world location it
    // came from (`LFGMgr::TeleportPlayer(player, true)` -> `TeleportToBGEntryPoint`),
    // but only when that location is on another map: a bot that was saved inside the
    // instance and logged in there has its join position set to that same spot
    // (`Player::SetBGData` at login), so the teleport would land it on the instance
    // map again and the bot would be erased from `_botsToSendOut` while still parked
    // (live: Wailing Caverns, `Player Quiver is being teleported out. Current Map 43 -
    // Expected Map 43`). A same-map join position therefore falls through to the
    // homebind, which is on the mainland by construction.
    // The run.leave row's instance block, read while the bot still stands in the instance (a far teleport
    // takes it off the map).
    uint32 const leaveDungeonId = GroupLfgDungeonOfMap(mapId, uint32(bot->GetMap()->GetDifficultyID()));
    uint32 const leaveInstanceId = GroupInstanceIdOf(bot, mapId);
    ObjectGuid const leaveGroup = bot->GetGroup() ? bot->GetGroup()->GetGUID() : ObjectGuid::Empty;

    bool moved = bot->GetBattlegroundEntryPoint().GetMapId() != MAPID_INVALID
        && bot->GetBattlegroundEntryPoint().GetMapId() != mapId
        && bot->TeleportToBGEntryPoint();
    if (!moved)
    {
        if (!bot->TeleportTo(bot->m_homebind))
        {
            GroupRow("run", "leave", bot, 0).Str("result", "stuck").Str("why", when).Str("to", "homebind")
                .UInt("on_map", mapId).Emit();
            return true;
        }
    }

    BotEvent ev("Group", "run", "leave");
    ev.Bot(bot).By("framework");
    GroupInstanceBlock(ev, leaveDungeonId, leaveGroup, leaveInstanceId).Str("result", "teleported").Str("why", when)
        .Str("to", moved ? "entry" : "homebind").UInt("on_map", mapId).Emit();
    return true;
}

void BotLfgMgr::CheckBotsSentOut()
{
    for (std::map<ObjectGuid, SendOut>::iterator it = _botsToSendOut.begin(); it != _botsToSendOut.end();)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!bot)
        {
            it = _botsToSendOut.erase(it);            // logged out: nothing to move
            continue;
        }

        // A bot standing in another instance than the one its run ended in is in a later run (the finder
        // seated it again): that instance is not this send-out's to leave. A retry after the run ended
        // would otherwise teleport the new run's party out (`party_gone`).
        if (bot->IsInWorld() && bot->GetMap()->IsDungeon() && it->second.InstanceId && bot->GetInstanceId() != it->second.InstanceId)
        {
            it = _botsToSendOut.erase(it);
            continue;
        }

        uint32 const waitedMs = getMSTimeDiff(it->second.SinceMs, getMSTime());
        if (!SendBotOutOfInstanceIfStuck(bot, Trinity::StringFormat("{} s after the run ended", (waitedMs + 500) / 1000)))
        {
            ++it;                                     // a teleport out is in flight
            continue;
        }

        it = _botsToSendOut.erase(it);
    }
}

void BotLfgMgr::ResolveHeadlessDungeonRun(Group* group, std::string const& humanName, uint32 dungeonId,
    std::vector<ObjectGuid> const& bots, std::string const& why)
{
    ObjectGuid const gguid = group->GetGUID();
    if (!dungeonId)
        dungeonId = sLFGMgr->GetDungeon(gguid, true);

    bool const requeue = sBotConfig->Dungeon.QueueWithoutPlayer;

    // A re-queued run goes on (its `finder.queue result=requeued` row says so); a run that leaves ends with no human.
    if (requeue && RequeueDungeonRun(group, dungeonId, bots))
        return;

    // One `run.end` per run - a run the dungeon manager drives writes it itself (with its counts) when its
    // departure starts, so the end is latched there; a run no driver owns gets the sweep's own row.
    if (!BotInstanceController::LatchRunEnd(gguid, "no_human", why))
        GroupRowOf("run", "end", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("ended_by", "no_human").Str("why", why).Str("human", humanName).UInt("bots", bots.size())
            .Bool("requeue", requeue).Emit();

    LeaveDungeonRun(gguid, bots, requeue ? "the finder refused to re-queue the run" : why);
}

bool BotLfgMgr::RequeueDungeonRun(Group* group, uint32 dungeonId, std::vector<ObjectGuid> const& bots)
{
    // The only path that starts a role check for a whole party is `LFGMgr::JoinLfg`'s
    // *group* branch, and `isContinue` (an LFG group whose state is not
    // FINISHED_DUNGEON) forces the dungeons to the run's own - so the re-queue is
    // for the dungeon the bots are already in and the finder only has to find the
    // roles the party is missing. The manager's own bots answer the role check
    // (`AnswerRoleCheck` reads the assignment, else seats the class), and the
    // filler's own sweeps queue replacements for the deficits that shows.
    Player* leader = ObjectAccessor::FindConnectedPlayer(bots.front());
    if (!leader)
        return false;

    uint8 roles = GetRole(leader->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER);
    if (!roles)
        roles = AllowedLfgRoles(leader) & uint8(~lfg::PLAYER_ROLE_LEADER);
    if (!roles)
        return false;

    // The run's *own* dungeon, passed explicitly. An empty set was here on the reading that
    // `isContinue` replaces it - and it does (`JoinLfg` clears and re-inserts it for a group whose
    // LFG state is not FINISHED_DUNGEON) - but `JoinLfg` returns on the empty set *before* that
    // branch (`if (!player || !player->GetSession() || dungeons.empty()) return;`), so the re-queue
    // this function exists for queued nothing at all and its caller's fallback took the bots out of
    // the run. `dungeonId` is the id the run recorded (`sLFGMgr::GetDungeon(gguid, true)`), which is
    // what the role check and the queue entry are built from.
    if (!dungeonId)
    {
        GroupRowOf("finder", "queue", ObjectGuid::Empty, 0, group->GetGUID(), RunInstanceOf(group->GetGUID(), 0, bots))
            .Str("result", "none").Str("why", "no_lfg_dungeon_id").Emit();
        return false;
    }

    lfg::LfgDungeonSet dungeons;
    dungeons.insert(dungeonId);

    uint8 const declared = uint8(roles | lfg::PLAYER_ROLE_LEADER);
    sLFGMgr->JoinLfg(leader, declared, dungeons);

    // `JoinLfg` refuses silently, so its state is the only answer.
    uint8 const after = uint8(sLFGMgr->GetState(leader->GetGUID()));
    if (after != lfg::LFG_STATE_ROLECHECK && after != lfg::LFG_STATE_QUEUED && after != lfg::LFG_STATE_PROPOSAL)
    {
        GroupRowOf("finder", "queue", leader->GetGUID(), dungeonId, group->GetGUID(), RunInstanceOf(group->GetGUID(), dungeonId, bots))
            .Str("result", "rejected").Str("why", "requeue_refused").UInt("roles", declared)
            .Str("lfg_state", LfgStateNameText(after)).Emit();
        return false;
    }

    GroupRowOf("finder", "queue", leader->GetGUID(), dungeonId, group->GetGUID(), RunInstanceOf(group->GetGUID(), dungeonId, bots))
        .Str("result", "requeued").UInt("roles", roles).Str("role", lfg::GetRolesString(roles))
        .Str("lfg_state", LfgStateNameText(after)).Emit();
    return true;
}

void BotLfgMgr::QueueLeaveDungeonRun(ObjectGuid gguid, std::vector<ObjectGuid> const& bots, std::string const& why)
{
    std::lock_guard<std::mutex> lock(_pendingLeaveMutex);
    for (PendingLeave const& pending : _pendingLeaves)
        if (pending.Group == gguid)
            return; // the same run's leave is already queued (a wipe/leash tick can repeat before the drain)

    _pendingLeaves.push_back(PendingLeave{ gguid, bots, why });
}

uint32 BotLfgMgr::ReleaseStagedRun(ObjectGuid guid, std::vector<ObjectGuid> const& block)
{
    // An offline bot's group is the one the group loader registered with the finder.
    Player* const own = ObjectAccessor::FindConnectedPlayer(guid);
    Group* const group = own ? own->GetGroup() : sGroupMgr->GetGroupByGUID(sLFGMgr->GetGroup(guid));
    if (!group || !group->isLFGGroup() || !group->IsMember(guid))
        return 0;

    for (Group::MemberSlot const& slot : group->GetMemberSlots())
        if (Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid))
            if (!member->GetSession()->IsBotSession() || sBotMgr->IsSelfBotSession(member->GetSession()))
                return 0;

    ObjectGuid const gguid = group->GetGUID();
    std::vector<ObjectGuid> bots;
    for (ObjectGuid const& member : block)
        if (group->IsMember(member))
            bots.push_back(member);

    // Raised and out of combat first: the spec restore of the way out is not parked, and the stage's gear and
    // spec lines do not meet a dead bot.
    for (ObjectGuid const& member : bots)
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(member); bot && bot->IsInWorld())
        {
            RaiseForStage(bot);
            bot->CombatStop(true);
            // A spell still in flight resolves its target by guid on the caster's map: in the next instance it
            // would hit the creature that has the same guid and pull it.
            bot->InterruptNonMeleeSpells(true);
            bot->m_Events.KillAllEvents(false);
        }

    LeaveDungeonRun(gguid, bots, "staged again");

    // `LeaveDungeonRun` rolls out only the members that are online.
    for (ObjectGuid const& member : bots)
        if (Group* left = sGroupMgr->GetGroupByGUID(gguid); left && left->IsMember(member))
            left->RemoveMember(member, GROUP_REMOVEMETHOD_DEFAULT, ObjectGuid::Empty, "staged again");

    TC_LOG_INFO("bots", "Staged again: {} bots left the finder run of LFG group {}", bots.size(), gguid.ToString());
    return uint32(bots.size());
}

bool BotLfgMgr::LeaveStrayInstance(Player* bot)
{
    if (!bot->GetMap()->IsDungeon() || bot->GetGroup())
        return false;

    SendBotOutOfInstance(bot, "staged again");
    return true;
}

void BotLfgMgr::RaiseForStage(Player* bot)
{
    if (bot->IsAlive())
        return;

    bot->ClearResurrectRequestData();
    bot->ResurrectPlayer(1.0f);
    bot->SpawnCorpseBones();
}

void BotLfgMgr::LeaveDungeonRun(ObjectGuid gguid, std::vector<ObjectGuid> const& bots, std::string const& why)
{
    bool const lfgRun = [&]
    {
        Group const* group = sGroupMgr->GetGroupByGUID(gguid);
        return group ? group->isLFGGroup() : !GetStagedInstanceMap(gguid);
    }();
    for (ObjectGuid const& guid : bots)
    {
        // The group may be gone: removing the members before this one disbanded it. Every listed member still
        // gives up its seat, and one stranded on the run's map is still sent out.
        Group* group = sGroupMgr->GetGroupByGUID(gguid);

        RestoreAfterLfg(ObjectAccessor::FindConnectedPlayer(guid), guid, why);
        _assignment.erase(guid);
        _staleDungeonSinceMs.erase(guid);
        if (sBotPoolMgr->IsBotStaged(guid))
            _stagedRunDone.insert(guid);

        // A member of the run may still be booked as one of a wait's fill bots;
        // the run it was placed in is gone, so no fill may claim it any more.
        for (std::map<ObjectGuid, HumanFill>::iterator fill = _fills.begin(); fill != _fills.end(); ++fill)
            fill->second.Bots.erase(guid);

        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
        if (!bot)
            continue;

        // The run's dungeon and instance, read while the bot is still a member and on the map. A stage's
        // `instance` group has no LFG record to read.
        uint32 const leaveDungeonId = lfgRun ? sLFGMgr->GetDungeon(gguid, true) : 0;
        uint32 leaveInstanceId = GroupInstanceIdOf(bot, GroupDungeonMapOf(leaveDungeonId));
        if (!leaveInstanceId)
            leaveInstanceId = RunInstanceOf(gguid, leaveDungeonId, bots);

        // The core's own roll-out, and `GROUP_REMOVEMETHOD_DEFAULT` and never
        // `LEAVE`: `LFGGroupScript::OnRemoveMember` casts `LFG_SPELL_DUNGEON_DESERTER`
        // only for a member's *own* leave, and this departure is the manager's, not
        // the bot's. The same call teleports the member out of the instance
        // (`LFGMgr::TeleportPlayer(player, true)`) and clears its LFG state.
        if (group)
            group->RemoveMember(guid, GROUP_REMOVEMETHOD_DEFAULT, ObjectGuid::Empty, why.c_str());

        // A teleport the finder started - the roll-out's own way out, which the `RemoveMember`
        // above starts - may still be in flight, and it is left alone: the socket-less session
        // finishes it on the bot's own tick (`BotMgr::AcknowledgeTeleport` drives the
        // suspend-token and world-port handshakes). Clearing its state strands the bots between maps; starting a
        // *second* teleport while one is pending aborts the worldserver -
        // `Player::TeleportTo` re-enters `Map::RemovePlayerFromMap` for a player the pending
        // transfer had already dequeued, and `Map.cpp:943` asserts on exactly that
        // (`ASSERTION FAILED: remove`). Waiting is the only safe answer, and
        // `SendBotOutOfInstance` below re-checks once the transfer has landed.
        bool const wasTeleporting = bot->GetTeleportState() != TeleportState::NotTeleporting;

        // The two auras of the run go with it: `LFGMgr::JoinLfg` refuses a join
        // while either is up, so a bot that left a run still carrying them could
        // not be picked by the next fill - the freedom this exists for. Removed
        // even though the roll-out above never cast them (`DEFAULT`, not `LEAVE`),
        // because a run can have been entered with one already.
        bool const hadDeserter = bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER);
        bool const hadCooldown = bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
        bot->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_DESERTER);
        bot->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_COOLDOWN);

        // ... and it has to be *out* of the instance, not only out of the run: the
        // roll-out's own teleport out is a no-op for a bot that logged in inside the
        // run's map (see `SendBotOutOfInstance`).
        SendBotOutOfInstance(bot, "after the run ended");

        {
            BotEvent ev("Group", "run", "leave");
            ev.Bot(bot).By("framework");
            GroupInstanceBlock(ev, leaveDungeonId, gguid, leaveInstanceId).Str("result", "left_group").Str("why", why)
                .Str("to", "entry").Bool("had_deserter", hadDeserter).Bool("had_cooldown", hadCooldown)
                .Bool("teleport_in_flight", wasTeleporting).Emit();
        }
    }
}
