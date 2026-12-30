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

#include "BotCompletionOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGuideMgr.h"
#include "BotBoonOrders.h"
#include "BotCombatMetrics.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotEncounter.h"
#include "BotEndChest.h"
#include "BotFloorOrders.h"
#include "BotForcesOrders.h"
#include "BotGateOrders.h"
#include "BotGroupEvent.h"
#include "BotGuideWalkOrders.h"
#include "BotHoldOrders.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotPerf.h"
#include "BotPrepOrders.h"
#include "BotPullChainRules.h"
#include "BotPullDensity.h"
#include "BotPullerOrders.h"
#include "BotKeystoneOrders.h"
#include "BotPassageOrders.h"
#include "BotRotationMgr.h"
#include "BotRoutePhase.h"
#include "BotShelterOrders.h"
#include "BotStageMgr.h"
#include "BotRecoveryOrders.h"
#include "BotRouter.h"
#include "BotQuestMgr.h"
#include "MiscPackets.h"
#include "WorldSession.h"

namespace
{

    /// A group a stage file's `instance` line put into an instance (`BotLfgMgr::RegisterStagedGroup`) holds its
    /// run on `map` with no LFG record: the stage registered it for that map, the bot stands on it, and every
    /// member online is a bot. A finder group is not one of these; it is driven by its LFG state.
    bool StagedInstanceRunHolds(Group* group, Map const* map)
    {
        if (!group || !map || group->isLFGGroup())
            return false;
        uint32 const stagedMap = sBotLfgMgr->GetStagedInstanceMap(group->GetGUID());
        return stagedMap && stagedMap == map->GetId() && !GroupHasRealPlayer(group);
    }
    /// How long an all-bot run may have no tank before it is left.
    constexpr uint32 BOT_DUNGEON_TANKLESS_SECONDS = 60;
    /// How far from the landing point the entry settle *looks* for a creature
    /// that would aggro it (`Creature::GetAttackDistance` clamps every aggro
    /// radius at 45 yd, so a scan this wide cannot miss the one that matters).
    /// The scan is a diagnostic, not a gate: what it finds is a fact about the
    /// instance's entrance coordinate (point), which no behaviour can
    /// fix - the run says so instead of pretending the settle keeps a party out
    /// of a fight it never had a choice about.
    constexpr float BOT_DUNGEON_ENTRY_POCKET_YARDS = 45.0f;
}


BotDungeonMgr* BotDungeonMgr::instance()
{
    static BotDungeonMgr instance;
    return &instance;
}

bool BotDungeonMgr::IsRefillState(Group* group, uint8 state) const
{
    if (state != lfg::LFG_STATE_ROLECHECK && state != lfg::LFG_STATE_QUEUED && state != lfg::LFG_STATE_PROPOSAL)
        return false;
    if (!group || !group->isLFGGroup() || !IsDrivingGroup(group->GetGUID()) || GroupHasRealPlayer(group))
        return false;
    BotRunRef const run = BotRunRef::OfGroup(group->GetGUID());
    return run && !run->Ending && run->End.EndedBy.empty();
}

bool BotDungeonMgr::IsRunEnding(ObjectGuid group) const
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    return run && (run->Ending || !run->End.EndedBy.empty() || run->End.EndWritten);
}

bool BotDungeonMgr::IsDrivingGroup(ObjectGuid group) const
{
    return !group.IsEmpty() && BotRunRef::OfGroup(group);
}

bool BotDungeonMgr::HoldsRunOnMap(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    {
        BotRunRef const run = BotRunRef::OfGroup(group->GetGUID());
        if (!run || run->MapId != bot->GetMapId())
            return false;
    }

    Map const* const map = bot->GetMap();
    if (StagedInstanceRunHolds(group, map))
        return true;
    return map && sLFGMgr->inLfgDungeonMap(bot->GetGUID(), map->GetId(), map->GetDifficultyID());
}

uint32 BotDungeonMgr::GetRunInstanceId(ObjectGuid group) const
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    return run ? run->InstanceId : 0;
}

bool BotDungeonMgr::LatchRunEnd(ObjectGuid group, char const* endedBy, std::string const& why)
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    if (!run)
        return false;
    if (run->End.EndedBy.empty())
        run->End.EndedBy = endedBy;
    BotCompletionOrders::WriteRunEnd(*run, why, nullptr);
    return true;
}

bool BotDungeonMgr::IsDrivingRun(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return false;

    if (!sBotConfig->Dungeon.Goal.Enabled)
        return false;

    // The parent's own trigger: the bot's LFG state is
    // `dungeon` *and* the map it stands on is that dungeon's.
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    Map const* const map = bot->GetMap();
    if (StagedInstanceRunHolds(group, map))
        return true;

    if (!map || !sLFGMgr->inLfgDungeonMap(bot->GetGUID(), map->GetId(), map->GetDifficultyID()))
        return false;

    lfg::LfgState const state = sLFGMgr->GetState(bot->GetGUID());
    if (state == lfg::LFG_STATE_DUNGEON)
        return true;

    // A driven all-bot run that re-queues for its missing roles (`BotLfgMgr::RefillShortDungeonRuns`) is in
    // role check / queue / proposal while it stays in its dungeon: it keeps going, the finder only adds members.
    if (IsRefillState(group, uint8(state)))
        return true;

    // `FINISHED_DUNGEON` is the *ending phase* (`Run::Ending`): the finder flips
    // every member to it on the tick of the final encounter's killing blow, and a
    // run this manager is already driving stays its own until the party is really
    // out. Standing down on that state is exactly what lost the kill that ended
    // the dungeon, its loot and the departure. A group this process never drove is
    // not entered here - a run always starts in the `dungeon` state.
    if (state != lfg::LFG_STATE_FINISHED_DUNGEON)
        return false;

    // ... but only for the all-bot parties this process drives: a run a human is
    // in is hers to end through the finder's own UI, and the layer stands down
    // there exactly as it always did.
    return IsDrivingGroup(group->GetGUID()) && !GroupHasRealPlayer(group);
}

Player* BotDungeonMgr::ResolvePuller(Player* bot)
{
    if (!IsDrivingRun(bot))
        return nullptr;

    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    // The party's tank: the role the finder holds for this run, else - for a
    // party the finder knows no role for - the specialization's own
    // (`BotLfgMgr::IsPartyTank` is the one definition of "the party's tank",
    // which the threat discipline and the healer's target picker already read).
    // Resolved from the group every time and never cached across ticks, so it is
    // the same answer the first tick of a run as the hundredth.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive())
            continue;

        if (sBotLfgMgr->IsPartyTank(member))
            return member;
    }

    return nullptr;
}

Player* BotDungeonMgr::GetMarchAnchor(Player* bot)
{
    if (!bot)
        return nullptr;

    Player* const puller = ResolvePuller(bot);
    return (puller && puller != bot) ? puller : nullptr;
}

bool BotDungeonMgr::IsMarchAnchor(Player* bot)
{
    return bot && ResolvePuller(bot) == bot;
}

void BotDungeonMgr::UpdateBot(Player* bot, uint32 /*diff*/, bool movementOverridden, bool& mayHoldRunPlace)
{
    BotPerf::Scope const perfScope(BotPerf::Id::DungeonUpdateBot);
    if (!bot || !bot->IsInWorld())
        return;

    Group* const group = bot->GetGroup();

    // The bot's items in the chest at the end of a keystone run, in a party it drives and in a real player's alike.
    if (BotEndChest::Execute(bot, movementOverridden))
        return BotInstanceLog::Because("end_chest");

    // `IsDrivingRun` is false for a bot with no group, so the group is tested first.
    if (!group || !BotPerf::Timed(BotPerf::Id::DungeonDrivingCheck, [&] { return IsDrivingRun(bot); }))
    {
        // Not in a run any more (or the layer is off): give up the bot's place.
        // The run's summary line is written when the last member has left.
        // A place (and the nav state that goes with one) is only ever made by this bot's own run path below
        // (`EnsureRun`) or moved with its group's run while it holds one, so once the registry holds none for it
        // there is nothing to give up until the run path is taken again.
        if (!mayHoldRunPlace)
            return;
        BotPerf::Scope const leaveScope(BotPerf::Id::DungeonLeaveRun);
        BotInstanceController::LeaveRun(bot->GetGUID(), bot);
        mayHoldRunPlace = sBotMgr->GetInstanceRegistry().CountBot(bot->GetGUID()) != 0;
        return;
    }

    mayHoldRunPlace = true;

    uint32 const now = getMSTime();
    // The instance's controller holds the run; its lock is held for the rest of this tick, so the per-bot steps
    // below take the run as `Run&` (a step that ends the run releases the controller from the registry; this
    // reference keeps it alive until the tick returns).
    std::shared_ptr<BotInstanceController> controller;
    BotInstanceController::Lock controllerLock;
    Run* const ensured = BotPerf::Timed(BotPerf::Id::DungeonEnsureRun,
        [&] { return BotInstanceController::EnsureRun(bot, group, controller, controllerLock); });
    if (!ensured)
        return;
    Run& run = *ensured;
    // Why the puller stands, on change (`Group.pull.stand_reason`): the step that ends this tick names its reason.
    BotInstanceLog::StandScope const standScope(run.Tank == bot->GetGUID() ? bot : nullptr);
    // The run lookups of the steps below answer from one registry lookup (inert inside `BotAI`'s own scope).
    BotRunRef::TickScope const runView(bot->GetGUID());
    // The world tick the run's own bookkeeping is stamped with (the kill book's credit uses the same stamp).
    uint32 const tickMs = GameTime::GetGameTimeMS();

    // The run's own damage/threat account (Bot.Debug.CombatMetrics): a no-op
    // with the key off, and only ever ticked for a bot inside a driven run.
    sBotCombatMetrics->UpdateRun(bot);

    // The run's sync book reads the whole party, so the first member of the world tick syncs it for all; a member
    // whose own death, return or arrival the book has not seen syncs it again, as the controller's recovery and the
    // puller's resolution read that fact on the member's own tick.
    {
        auto const booked = run.Alive.find(bot->GetGUID());
        bool const ownDue = BotRunTick::MemberSyncDue(bot->GetMapId() == run.MapId, booked != run.Alive.end(),
            booked != run.Alive.end() && booked->second, bot->IsAlive());
        bool const firstInTick = run.Tick.Sync.Claim(tickMs);
        BotPerf::CountCall(BotPerf::Id::DungeonSyncGate, firstInTick || ownDue);
        if (firstInTick || ownDue)
        {
            BotPerf::Scope const syncScope(BotPerf::Id::DungeonSyncRun);
            SyncRun(*controller, bot, run, now);
        }
    }

    // The guide of the instance map the party is running (once per run): the
    // whole guide-driven branch hangs on it, and a map without one keeps the
    // proximity pack finder.
    {
        BotPerf::Scope const guideScope(BotPerf::Id::DungeonGuide);
        BotGuideWalkOrders::ResolveGuide(bot, run);
        BotGuideWalkOrders::SeedGuideFromBosses(bot, run);
        BotGuideWalkOrders::ApplyStagedGuideStart(bot, run);
    }

    if (!bot->IsAlive())
    {
        BotInstanceLog::Because("dead");
        // A downed member's run work is the controller's (`BotRecoveryOrders`: the wipe latch, its bound and the
        // corpse's call, read by `BotAI::HandleDungeonDeath`); its own tick still takes it out of an ending run once the
        // last pack is paid, as a party that died mid-ending has no living tick left.
        if (run.Ending)
        {
            BotGuideWalkOrders::FinishLinkedGuideSteps(bot, run, now);
            BotCompletionOrders::UpdateEnding(bot, run, now);
        }
        // A bot that dies mid-hop drops the hop with its life.
        BotCrossOrders::Forget(*controller, bot->GetGUID());
        return;
    }

    BotPerf::Scope crossScope(BotPerf::Id::DungeonCross);
    // A run with no tank can never pull; past its bound it is left.
    if (UpdateTankless(bot, run, now))
        return BotInstanceLog::Because("tankless");

    // A nav-link hop owns the tick while it is in flight - the
    // straight spline is re-emitted, the march's own point moves are held off,
    // and the hop ends on arrival at the far mouth or on its deadline. It sits
    // after the run's own bookkeeping (`SyncRun` / `ResolveGuide`) and before the
    // wipe cascade, exactly where the march would otherwise begin. A hazard
    // escape or a wipe outranks the hop (it is dropped inside `BotCrossOrders::Execute`),
    // so passing both in lets the mechanic own the tick.
    if (BotCrossOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("crossing");
    crossScope.Stop();

    // A member on a ledge no path leads off goes back to the party's floor before anything else walks it (`BotFloorOrders`).
    if (BotFloorOrders::Execute(bot, run, now))
        return BotInstanceLog::Because("floor");

    // A bot frozen by a chase the pathfinder cannot
    // route never reaches a march emit site, so the crossing is asked here
    // against the target it cannot close on. Only after `Execute` (a hop in
    // flight owns the tick) and before the wipe cascade.
    if (BotPerf::Timed(BotPerf::Id::DungeonStallProbe, [&] { return BotCrossOrders::StallProbe(*controller, bot, run, now, movementOverridden); }))
        return BotInstanceLog::Because("crossing");

    // The ending phase (the finish half of), now entered on the
    // run's *own* completion decision: a full clear of the
    // map's boss encounters minus the ones the instance script summons. The
    // finder completes a dungeon by flipping every member to `FINISHED_DUNGEON`
    // *in the same tick* as the final encounter's killing blow, so that state is
    // not the trigger (standing down on it would leave the last kill uncredited,
    // its corpse unlooted, and the party in the finder group and the instance): a run
    // whose final encounter dies before the rest keeps clearing, and the flip is
    // only the fallback (a map with no boss list) and the clock for
    // `Bot.Dungeon.CompletionGraceSeconds`.
    // The full clear reads the instance script's boss states and the finder's state, which the finder flips for every
    // member at once: the first member of the world tick decides it for the run.
    if (!run.Ending)
    {
        bool const firstInTick = run.Tick.Completion.Claim(tickMs);
        BotPerf::CountCall(BotPerf::Id::DungeonCompletionGate, firstInTick);
        if (firstInTick)
        {
            BotPerf::Scope const completionScope(BotPerf::Id::DungeonCompletion);
            BotCompletionOrders::UpdateCompletion(*controller, bot, run, now);
        }
    }

    // The pack's own book runs *before* anything state-driven: the creature whose
    // death ended the dungeon has to be credited, logged and looted before the
    // party can be taken out from under it.
    {
        BotPerf::Scope const packScope(BotPerf::Id::DungeonPack);
        BotPullerOrders::UpdatePack(bot, run, now);
        BotPullerOrders::UpdateCommitted(*controller, bot, run, now);
    }

    BotPerf::Scope tailScope(BotPerf::Id::DungeonTail);
    if (run.Ending)
    {
        BotInstanceLog::Because("run_ending");
        BotGuideWalkOrders::FinishLinkedGuideSteps(bot, run, now);
        BotCompletionOrders::UpdateEnding(bot, run, now);
        return;
    }

    // The controller's shelter order (`BotShelterOrders`): the member walks into its shelter from an instance hazard and
    // holds there. The walk owns the member's movement for the tick (the tank's pull and walk wait for it, and so do
    // its run-back and its regroup).
    if (BotShelterOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("shelter");

    // The controller's death and wipe recovery (`BotRecoveryOrders`): a member running back along the cleared route, or
    // holding at the regroup point until the party resumes. It owns the member's movement, and holds the puller's pull.
    if (BotPerf::Timed(BotPerf::Id::DungeonWipe, [&] { return BotRecoveryOrders::Execute(*controller, bot, run, now, movementOverridden); }))
        return BotInstanceLog::Because("recovery");

    // The party's walk past creatures it does not fight (`BotPassageOrders`): everybody's movement until it ends.
    if (BotPassageOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("passage");

    // The member's part of the run's first gather (`BotPrepOrders`: its entry quests, its drinks and carried consumables,
    // the party's objects). An order in progress owns the member's movement for the tick.
    if (BotPrepOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("prep");

    // The controller's keystone and boon orders of this member (`BotKeystoneOrders`, `BotBoonOrders`).
    if (BotKeystoneOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("keystone");
    if (BotBoonOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("boon");
    // The member's crowd control of a creature the party works beside (`BotHoldOrders`): it stands before the use below.
    if (BotHoldOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("control");
    // The member's own use of a dungeon gate's spawn (`BotGateOrders`), away from the party's walk.
    if (BotGateOrders::Execute(*controller, bot, run, now, movementOverridden))
        return BotInstanceLog::Because("gate");

    // The cohesion row is written before the puller acts, so a gate use or a pull in this tick reads
    // after the shape it was decided on (the leash's own end below takes the whole tick: the run has been left and
    // `run` must not be touched again).
    {
        BotPerf::Scope const cohesionScope(BotPerf::Id::DungeonCohesion);
        BotPrepOrders::LogCohesion(*controller, bot, run, now);
    }
    tailScope.Stop();

    if (run.Tank == bot->GetGUID())
        if (BotPerf::Timed(BotPerf::Id::DungeonPuller, [&] { return BotPullerOrders::UpdatePuller(*controller, bot, run, now, movementOverridden); }))
            return;
}

bool BotDungeonMgr::UpdateTankless(Player* bot, Run& run, uint32 now)
{
    Group* const group = bot->GetGroup();
    if (!group || run.Ending || run.End.EndWritten || GroupHasRealPlayer(group))
    {
        run.End.TanklessSinceMs = 0;
        return false;
    }

    // Any member of the group, on any map, dead or alive: a tank that died or stands
    // outside is still the party's tank (the wipe policy owns that), one that logged
    // out or respecced is not.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && sBotLfgMgr->IsPartyTank(member))
        {
            run.End.TanklessSinceMs = 0;
            return false;
        }
    }

    if (!run.End.TanklessSinceMs)
    {
        run.End.TanklessSinceMs = now ? now : 1;
        return false;
    }

    if (getMSTimeDiff(run.End.TanklessSinceMs, now) < BOT_DUNGEON_TANKLESS_SECONDS * 1000u)
        return false;

    // The members on the run's map and the roster the end row names, read only when the bound has passed.
    std::vector<ObjectGuid> present;
    std::string roster;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member)
            continue;

        if (member->IsInWorld() && member->GetMapId() == run.MapId)
            present.push_back(member->GetGUID());
        if (!roster.empty())
            roster.append(", ");
        roster.append(Trinity::StringFormat("{} ({}, role {})", member->GetName(),
            BotRotationMgr::GetSpecName(uint32(member->GetPrimarySpecialization())),
            uint32(sBotLfgMgr->GetRole(member->GetGUID()))));
    }

    if (present.empty())
        return false;

    std::string const why = Trinity::StringFormat(
        "the run stood down with no tank: no member of the party has been its tank for {:.0f} s (bound {} s) - {} of {} member(s) on map {}: {}",
        getMSTimeDiff(run.End.TanklessSinceMs, now) / 1000.0f, BOT_DUNGEON_TANKLESS_SECONDS, present.size(),
        uint32(group->GetMembersCount()), run.MapId, roster);

    run.End.EndedBy = "tankless";
    BotCompletionOrders::WriteRunEnd(run, why, bot);

    // The run's existing exit, as the wipe bound and the human leash take it: out of
    // the finder group and the instance, the bots back onto their own routes and free
    // to queue. `run` must not be touched after this call.
    sBotLfgMgr->QueueLeaveDungeonRun(run.Group, present, why);
    return true;
}

bool BotDungeonMgr::MemberStillInRun(Player* member, Run const& run) const
{
    if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
        return false;

    if (StagedInstanceRunHolds(member->GetGroup(), member->GetMap()))
        return true;

    uint8 const state = uint8(sLFGMgr->GetState(member->GetGUID()));
    if (state == lfg::LFG_STATE_DUNGEON)
        return true;

    // The refill re-queue (see `IsDrivingRun`) keeps the run's books open.
    if (IsRefillState(member->GetGroup(), state))
        return true;

    // A member the finder has flipped to `FINISHED_DUNGEON` is still this run's
    // party while the run is in its ending phase, or while no real player is in
    // its group: an all-bot run keeps clearing after the finder's final encounter
    // dies (`UpdateCompletion` enters the ending phase only on its own full clear)
    // and `IsDrivingRun` keeps those bots driving. The run closes when the party is
    // really out, not when the dungeon's last boss died.
    if (state != lfg::LFG_STATE_FINISHED_DUNGEON)
        return false;

    if (run.Ending)
        return true;

    Group* const group = member->GetGroup();
    return group && !GroupHasRealPlayer(group);
}

void BotDungeonMgr::SyncRun(BotInstanceController& controller, Player* bot, Run& run, uint32 now)
{
    Group* const group = bot->GetGroup();
    if (!group)
        return;

    run.MapId = bot->GetMapId();
    // A stage's `instance` group has no LFG record: its run has no finder dungeon.
    run.DungeonId = group->isLFGGroup() ? sLFGMgr->GetDungeon(run.Group, true) : 0;
    // The run's instance, the join key of its structured-log rows.
    if (uint32 const instanceId = GroupInstanceIdOf(bot, run.MapId))
        run.InstanceId = instanceId;

    // A run whose map changed is a different run: the entrance captured on the old
    // map says nothing about this one.
    if (run.EntranceMap && run.EntranceMap != run.MapId)
    {
        run.EntranceMap = 0;
        run.EntranceX = run.EntranceY = run.EntranceZ = 0.0f;
    }

    // The puller: the party's tank (`ResolvePuller`), kept on the run for the
    // lines and for the tick's own gate - recomputed every tick, so a member
    // that leaves or logs in re-answers it.
    Player* const puller = ResolvePuller(bot);
    run.Tank = puller ? puller->GetGUID() : ObjectGuid::Empty;

    uint32 members = 0;
    uint32 deadOnMap = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        ++members;

        // The run's own entrance: the first position this
        // party is seen at *on this map* - which is where the finder put the first
        // member in (`LFGMgr::TeleportPlayer` sends everyone else to that member),
        // and so the point a wipe regroups at. Captured once per run, by whichever
        // member ticks first.
        if (!run.EntranceMap)
        {
            run.EntranceMap = run.MapId;
            run.EntranceX = member->GetPositionX();
            run.EntranceY = member->GetPositionY();
            run.EntranceZ = member->GetPositionZ();

            RunBlockRow("enter", member, run.DungeonId, run.Group, run.InstanceId).Str("what", "entrance")
                .Real("x", run.EntranceX).Real("y", run.EntranceY).Real("z", run.EntranceZ).Emit();
        }

        bool const alive = member->IsAlive();
        if (!alive)
            ++deadOnMap;

        // One `run.enter what=member` row per member, the first tick it is seen on the run's map.
        if (run.Alive.find(member->GetGUID()) == run.Alive.end())
            RunBlockRow("enter", member, run.DungeonId, run.Group, run.InstanceId, "bot").Str("what", "member")
                .Bool("alive", alive).Emit();

        bool& wasAlive = run.Alive[member->GetGUID()];
        if (wasAlive && !alive)
        {
            ++run.Deaths;
            BotRecoveryOrders::NoteDeath(run, member->GetGUID(), now);
            BotPrepOrders::NoteMemberAlive(controller, run, member->GetGUID(), false, now);
            // The death's own position is on the line: the whole
            // item is about a party dying at the *same* two coordinates over and
            // over, and a distance to the ticking member cannot show that.
            // The member's own `Combat.death.died` row (dungeon_map) is the record.
            (void)bot;
        }
        else if (!wasAlive && alive)
        {
            // A member that just came back (or joined) is a member again: only
            // the death transition is logged, the recovery line is
            // `BotAI::HandleCorpseRecovery`'s own. The run may pull again once the
            // last recovering member is up.
            BotRecoveryOrders::NoteRaised(run, member->GetGUID());
            BotPrepOrders::NoteMemberAlive(controller, run, member->GetGUID(), true, now);
            BotEvent("Group", "run", "sync").Bot(member).Str("result", "alive_again").Str("group", run.Group.ToString()).Emit();
        }

        wasAlive = alive;
    }

    // The live roster the wipe test reads: never
    // `run.Deaths`, which is cumulative - a run that has taken three deaths over
    // ten minutes and stands at full health is not wiping.
    BotRecoveryOrders::NoteRoster(run, members, deadOnMap);

    if (!run.End.StartLogged)
    {
        // One line per run, once, naming what the run is and who leads it. A run
        // with *no* tank says so - it is the reason a party stands still instead
        // of advancing, and a silent start would hide that.
        run.End.StartLogged = true;
        run.StartedMs = now ? now : 1;

        Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "start")
            .Str("puller", tank ? tank->GetName() : std::string()).UInt("members", members).Bool("has_tank", tank != nullptr).Emit();

        // The run has just landed, so the entry settle opens
        // with it - the tank walks and pulls nothing until every live member of
        // the party is on this map and awake (see `BotPrepOrders::PartyHolds`), which keeps
        // the party at the landing point instead of marching away from the
        // members who are still on the loading screen. Whether that point is even
        // *safe* is a fact about the entrance coordinate rather than about
        // behaviour, so it is checked and said out loud here.
        BotPrepOrders::OpenEntrySettle(controller, run, now);

        LogEntryPocket(bot, run);

        RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "open")
            .UInt("timeout_s", uint32(std::max(0, sBotConfig->Dungeon.EntrySettleTimeoutSeconds)))
            .Emit();
    }
}

void BotDungeonMgr::LogEntryPocket(Player* bot, Run const& run) const
{
    struct PocketCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            // The creature's *own* aggro radius (`Creature::GetAttackDistance`,
            // the same number `CanStartAttack` compares against, clamped by the
            // core at 45 yd): this is the range in which the party cannot avoid
            // being seen, whatever they do.
            return creature->GetDistance(X, Y, Z) <= creature->GetAttackDistance(Bot);
        }
    } check{ bot, run.EntranceX, run.EntranceY, run.EntranceZ };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(run.EntranceX, run.EntranceY, bot->GetMap(), searcher, BOT_DUNGEON_ENTRY_POCKET_YARDS);

    if (found.empty())
    {
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
            .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", 0).Str("aggro_names", std::string()).Emit();
        return;
    }

    std::string names;
    for (Unit* unit : found)
        names += Trinity::StringFormat("{}{} (entry {})", names.empty() ? "" : ", ", unit->GetName(), unit->GetEntry());

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
        .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", found.size()).Str("aggro_names", names).Emit();
}

void BotDungeonMgr::StopBot(ObjectGuid guid)
{
    BotInstanceController::LeaveRun(guid, ObjectAccessor::FindConnectedPlayer(guid));
    std::lock_guard<std::mutex> lock(_walkInMutex);
    _walkIn.erase(guid);
}

std::size_t BotDungeonMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::size_t left = 0;
    left += sBotMgr->GetInstanceRegistry().CountBot(guid);
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        left += _walkIn.count(guid);
    }
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForBot(guid))
    {
        std::size_t chatKept = 0;
        controller->CountBotState(guid, chatKept);
        kept += chatKept;
    }
    kept += BotGuideWalkOrders::CountStagedStarts();
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock const controllerLock(*controller);
        std::size_t chatKept = 0;
        if (controllerLock.Owns())
            left += controller->CountBotState(guid, chatKept);
    }
    return left;
}

std::vector<BotDungeonMgr::RunStatus> BotDungeonMgr::GetRuns() const
{
    // Every controller in turn, one lock at a time (world thread: GM status, the stuck watchdog), in group order
    // as the single run map listed them.
    std::vector<RunStatus> status;
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock const controllerLock(*controller);
        if (!controllerLock.Owns())
            continue;
        for (auto const& entry : controller->Runs)
        {
            Run const& run = *entry.second;

            RunStatus line;
            line.Group = run.Group;
            line.MapId = run.MapId;
            line.DungeonId = run.DungeonId;
            line.Pulls = run.Pulls;
            line.Kills = run.Kills;
            line.Deaths = run.Deaths;
            line.Members = uint32(run.Alive.size());
            // A healers' hold, or the death and wipe recovery (a member running back, the party regrouping), waits.
            line.Holding = BotPrepOrders::HealersHolding(*controller, run) || run.Recovery.Active;

            Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
            if (tank)
                line.Puller = tank->GetName();

            uint32 alive = 0;
            for (std::pair<ObjectGuid const, bool> const& member : run.PackAlive)
                if (member.second)
                    ++alive;

            if (!run.Pack.empty())
            {
                Creature* const head = tank ? ObjectAccessor::GetCreature(*tank, run.Pack.front()) : nullptr;
                line.Pack = Trinity::StringFormat("{} (entry {}, {} of {} alive)",
                    head ? head->GetName() : std::string("<gone>"), head ? head->GetEntry() : 0,
                    alive, uint32(run.Pack.size()));
            }

            // The guide the run follows and the step it is on, plus what each member
            // was last told: the run's state, readable without the log.
            if (run.Guided && run.Guide)
            {
                line.Guide = run.Guide->Key;

                if (BotGuideStep const* step = BotGuideWalkOrders::CurrentGuideStep(run))
                    line.GuideStep = Trinity::StringFormat("step {}: {} '{}'{} at ({:.1f}, {:.1f}), floor {}",
                        step->Order, step->Action == BotGuideAction::Kill ? "kill" : "objective",
                        step->NpcName.empty() ? "-" : step->NpcName,
                        step->NpcId ? Trinity::StringFormat(" (entry {})", step->NpcId) : std::string(),
                        step->WorldX, step->WorldY, step->Floor);
            }

            for (std::pair<ObjectGuid const, std::string> const& tip : run.Walk.MemberTips)
            {
                Player* const member = ObjectAccessor::FindConnectedPlayer(tip.first);
                line.Tips.push_back(Trinity::StringFormat("{} {}", member ? member->GetName() : tip.first.ToString(), tip.second));
            }

            status.push_back(std::move(line));
        }
    }

    std::sort(status.begin(), status.end(), [](RunStatus const& a, RunStatus const& b) { return a.Group < b.Group; });

    return status;
}

namespace
{
    /// The walk-in's gather: a member within this many yards (3D) of the entrance's centre holds there for the party.
    constexpr float WALKIN_GATHER_YD = 60.0f;
    /// The longest a member holds at the entrance for a member that does not come.
    constexpr uint32 WALKIN_GATHER_MAX_MS = 180000;
    /// How long a member whose trip to the entrance failed waits before it asks the router again.
    constexpr uint32 WALKIN_RETRY_MS = 30000;
}

bool BotDungeonMgr::StartWalkIn(Player* leader, uint32 instanceMap, uint8 difficulty, std::string& reply)
{
    Group* group = leader ? leader->GetGroup() : nullptr;
    MapEntry const* mapEntry = sMapStore.LookupEntry(instanceMap);
    if (!group || !group->IsLeader(leader->GetGUID()))
    {
        reply = "walk-in refused: the leader leads no group";
        return false;
    }
    if (group->isLFGGroup())
    {
        reply = "walk-in refused: the group is a finder group";
        return false;
    }
    WorldLocation src, dst;
    std::string entranceNode;
    if (!mapEntry || !sBotRouter->DungeonEntrance(instanceMap, src, dst, &entranceNode))
    {
        reply = Trinity::StringFormat("walk-in refused: the router knows no entrance into map {}", instanceMap);
        return false;
    }

    // The leader's client asks for the difficulty; the handler sets it on the group (and resets the group's
    // instances of the old difficulty), as for a player.
    Difficulty const before = mapEntry->IsRaid() ? group->GetRaidDifficultyID() : group->GetDungeonDifficultyID();
    if (mapEntry->IsRaid())
    {
        WorldPackets::Misc::SetRaidDifficulty packet{ WorldPacket(CMSG_SET_RAID_DIFFICULTY) };
        packet.DifficultyID = int16(difficulty);
        packet.Legacy = 0;
        leader->GetSession()->HandleSetRaidDifficultyOpcode(packet);
    }
    else
    {
        WorldPackets::Misc::SetDungeonDifficulty packet{ WorldPacket(CMSG_SET_DUNGEON_DIFFICULTY) };
        packet.DifficultyID = int16(difficulty);
        leader->GetSession()->HandleSetDungeonDifficultyOpcode(packet);
    }
    Difficulty const after = mapEntry->IsRaid() ? group->GetRaidDifficultyID() : group->GetDungeonDifficultyID();
    if (uint32(after) != difficulty)
    {
        reply = Trinity::StringFormat("walk-in refused: the difficulty handler left the group on difficulty {} (asked {})", uint32(after), uint32(difficulty));
        return false;
    }

    sBotLfgMgr->RegisterStagedGroup(group->GetGUID(), instanceMap, Trinity::StringFormat("travel {} difficulty {}", instanceMap, uint32(difficulty)), true);
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        for (GroupReference const& ref : group->GetMembers())
            if (Player const* member = ref.GetSource())
                _walkIn.erase(member->GetGUID());
    }
    // The walk-in is a new travel order: a member's earlier stop (a trip that found no route) would leave its travel state
    // halted, and every trip it opens would report failed.
    for (GroupReference const& ref : group->GetMembers())
        if (Player const* member = ref.GetSource())
            if (sBotQuestMgr->IsStepStopped(member->GetGUID()))
                sBotQuestMgr->ResumeStopped(member->GetGUID(), "walk_in");
    TC_LOG_INFO("bots", "Walk-in: group {} led by {} set difficulty {} -> {} through the client handler; members travel to map {}'s entrance "
        "(map {} {:.1f} {:.1f} {:.1f}, lands map {} {:.1f} {:.1f} {:.1f}; {}); the leader may enter: transfer abort {}", group->GetGUID().ToString(), leader->GetName(), uint32(before), uint32(after),
        instanceMap, src.GetMapId(), src.GetPositionX(), src.GetPositionY(), src.GetPositionZ(), dst.GetMapId(), dst.GetPositionX(), dst.GetPositionY(), dst.GetPositionZ(),
        entranceNode, uint32(Map::PlayerCannotEnter(instanceMap, leader).Reason));
    BotEvent("Group", "walkin", "start").Bot(leader).UInt("map", instanceMap).UInt("difficulty", uint32(after)).UInt("difficulty_before", uint32(before))
        .UInt("members", group->GetMembersCount()).UInt("src_map", src.GetMapId()).Real("src_x", src.GetPositionX()).Real("src_y", src.GetPositionY())
        .Real("src_z", src.GetPositionZ()).Emit();
    reply = Trinity::StringFormat("walk-in: difficulty {} set by the leader's handler (was {}); the members travel to map {}'s entrance at map {} ({:.1f} {:.1f} {:.1f})",
        uint32(after), uint32(before), instanceMap, src.GetMapId(), src.GetPositionX(), src.GetPositionY(), src.GetPositionZ());
    return true;
}

bool BotDungeonMgr::UpdateWalkIn(Player* bot)
{
    Group* group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return false;
    uint32 const instanceMap = sBotLfgMgr->GetStagedTravelMap(group->GetGUID());
    if (!instanceMap || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    uint32 const now = getMSTime();
    if (bot->GetMapId() == instanceMap)
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        if (_walkIn.erase(bot->GetGUID()))
            BotEvent("Group", "walkin", "entered").Bot(bot).UInt("map", instanceMap).UInt("instance", bot->GetInstanceId())
                .UInt("difficulty", uint32(bot->GetMap()->GetDifficultyID())).Emit();
        return false;
    }
    // The fight is the rotation's (it ran before this layer); the trip waits for it to end.
    if (bot->IsInCombat())
        return true;

    WorldLocation src, dst;
    if (!sBotRouter->DungeonEntrance(instanceMap, src, dst))
        return false;

    WalkInState state;
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        state = _walkIn[bot->GetGUID()];
    }
    auto store = [&]()
    {
        std::lock_guard<std::mutex> lock(_walkInMutex);
        _walkIn[bot->GetGUID()] = state;
    };
    if (!state.StartLogged)
    {
        state.StartLogged = true;
        BotEvent("Group", "walkin", "travel").Bot(bot).UInt("map", instanceMap).UInt("from_map", bot->GetMapId()).Real("x", bot->GetPositionX())
            .Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("d_entrance", bot->GetMapId() == src.GetMapId() ? bot->GetExactDist(src) : -1.0f).Emit();
    }
    if (state.FailMs && getMSTimeDiff(state.FailMs, now) < WALKIN_RETRY_MS)
    {
        store();
        return true;
    }

    // The party gathers at the entrance and walks in together.
    if (!state.GatherDone && bot->GetMapId() == src.GetMapId() && bot->GetExactDist(src) <= WALKIN_GATHER_YD)
    {
        std::string missing;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player const* member = ref.GetSource();
            if (!member || member == bot || !member->IsInWorld() || !member->IsAlive() || member->GetMapId() == instanceMap)
                continue;
            if (member->GetMapId() == src.GetMapId() && member->GetExactDist(src) <= WALKIN_GATHER_YD)
                continue;
            missing += (missing.empty() ? "" : ",") + member->GetName();
        }
        if (!missing.empty())
        {
            if (!state.GatherSinceMs)
            {
                state.GatherSinceMs = now ? now : 1;
                bot->GetMotionMaster()->Clear();
                bot->StopMoving();
            }
            if (getMSTimeDiff(state.GatherSinceMs, now) < WALKIN_GATHER_MAX_MS)
            {
                if (!state.GatherLogged)
                {
                    state.GatherLogged = true;
                    BotEvent("Group", "walkin", "gather").Bot(bot).UInt("map", instanceMap).Str("waiting_for", missing)
                        .Real("d_entrance", bot->GetExactDist(src)).Emit();
                }
                store();
                return true;
            }
        }
        if (state.GatherSinceMs)
            BotEvent("Group", "walkin", "gathered").Bot(bot).UInt("map", instanceMap).UInt("held_ms", getMSTimeDiff(state.GatherSinceMs, now))
                .Str("missing", missing).Emit();
        // The gather ends once: a member that left the ring again (a fight, a knock-back) does not hold the party a second time.
        state.GatherDone = true;
    }

    switch (sBotQuestMgr->TravelToMap(bot, dst))
    {
        case BotQuestMgr::CrossMapTravel::Travelling:
            break;
        case BotQuestMgr::CrossMapTravel::Failed:
            state.FailMs = now ? now : 1;
            // The entrance edge is usable only when the instance lets the bot in (BotRouter's kind 10 rule).
            BotEvent("Group", "walkin", "travel_failed").Bot(bot).UInt("map", instanceMap).UInt("from_map", bot->GetMapId())
                .UInt("cannot_enter", uint32(Map::PlayerCannotEnter(instanceMap, bot).Reason))
                .Int("cannot_enter_condition", Map::PlayerCannotEnter(instanceMap, bot).MapDifficultyXConditionId)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("retry_s", WALKIN_RETRY_MS / IN_MILLISECONDS).Emit();
            break;
        case BotQuestMgr::CrossMapTravel::Arrived:
            store();
            return false;
    }
    store();
    return true;
}
