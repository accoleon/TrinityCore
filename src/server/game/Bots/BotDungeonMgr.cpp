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

#include "BotDungeonMgrInternal.h"
#include "BotBoonOrders.h"
#include "BotKeystoneOrders.h"
#include "BotRecoveryOrders.h"
#include "BotRouter.h"
#include "BotQuestMgr.h"
#include "MiscPackets.h"
#include "WorldSession.h"

namespace
{
    /// How often a member out of combat looks for a carried flask whose aura it lacks.
    constexpr uint32 BOT_DUNGEON_FLASK_CHECK_MS = 5000;
    /// A member that drinks carries at least this many drinks into a run, topped up to the stack.
    constexpr uint32 BOT_DUNGEON_DRINK_LOW = 5;
    constexpr uint32 BOT_DUNGEON_DRINK_STACK = 20;
    /// How often the kill book looks at the party's surroundings. A kill is
    /// credited from the corpse the book already recorded, so the scan only has
    /// to be faster than a creature's corpse stays: once a second.
    constexpr uint32 BOT_DUNGEON_BOOK_SCAN_MS = 1000;
    /// How often the credited corpses are looted. The pack's own loot window
    /// (`Bot.Dungeon.LootSeconds`) paces the *pack*; the book's loot pass is what
    /// covers a corpse the assist's fight left behind, and it runs on its own
    /// slower clock so a party does not re-open five loot views a tick.
    constexpr uint32 BOT_DUNGEON_LOOT_INTERVAL_MS = 1000;
    /// The reason a run's summary line carries when it ended *completed* rather than
    /// because the party walked out or the group fell apart. From the LFG state
    /// alone the two look identical: one is a finished dungeon, the other an
    /// abandoned one. Every ending this manager starts names its own reason
    /// (`Run::EndingReason` - a full clear, the finder's completion on a map with no
    /// boss list, or the grace's bound on a full clear that never came); this is the
    /// safety net for a run whose reason is somehow empty.
    constexpr char const* BOT_DUNGEON_ENDED_COMPLETE =
        "the dungeon's final encounter is done and the finder declared the run finished - the party left the finder group and the instance";

    /// Whether any member of `group` is a *real* player's session - the finder
    /// janitor's own question (`IsRealPlayer`). A run a human is in is hers to end
    /// through the finder's own UI, so the ending phase's departure is reserved for
    /// the all-bot parties this process drives.
    bool GroupHasRealPlayer(Group* group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (IsRealPlayer(reference.GetSource()))
                return true;

        return false;
    }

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
}


uint32 BotDungeonMgr::CountFightableAttackers(Player* bot, float maxDistanceYards) const
{
    if (!bot)
        return 0;

    // The fightable creatures already attacking \a bot, counted per creature with
    // the very predicate the pull density gate's `Engaged` uses (three members
    // hitting one mob is one attacker, not three). `IsFightableHostile` stays
    // file-local; this is the reference's `fightable_attackers_count()` exposed
    // for the group stuck watchdog. `maxDistanceYards <= 0` counts every attacker (the
    // false-combat test's unbounded meaning); a positive bound keeps only the
    // attackers the party can actually reach (the group stuck watchdog's "within reach" gate).
    uint32 count = 0;
    std::set<ObjectGuid> seen;
    for (Unit* attacker : bot->getAttackers())
    {
        Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
        if (!creature || !IsFightableHostile(bot, creature))
            continue;

        if (maxDistanceYards > 0.0f
            && !bot->IsWithinDist(creature, maxDistanceYards)
            && !bot->IsWithinMeleeRange(creature))
            continue;

        if (seen.insert(creature->GetGUID()).second)
            ++count;
    }

    return count;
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
    WriteRunEnd(*run, why, nullptr);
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

bool BotDungeonMgr::IsWipeRecovery(Player* bot) const
{
    if (!bot)
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;
    if (entry->Wipe && EncounterInProgress(bot))
        return true;
    return entry->Recovery.Holds.count(bot->GetGUID()) && !bot->IsInCombat();
}

bool BotDungeonMgr::EncounterInProgress(Player* bot) const
{
    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    return script && script->IsEncounterInProgress();
}

void BotDungeonMgr::FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now)
{
    // The final boss's death enters the ending phase in the same tick, before the guide loop runs again,
    // so the order linked to that boss would never get its `done` row. The run's tank says it here.
    if (!run.Guided || !run.Guide || run.Tank != bot->GetGUID())
        return;

    for (uint32 guard = 0; guard < 8; ++guard)
    {
        BotGuideStep const* step = CurrentGuideStep(run);
        DungeonEncounterEntry const* encounter = nullptr;
        if (!step || !GuideStepDone(bot, run, *step, now, encounter) || !encounter)
            return;

        auto doneRow = DungeonGuideRow("done", bot, run.Guide->Key, *step, run.Group, run.InstanceId);
        doneRow.UInt("ms", run.Walk.GuideStepMs ? getMSTimeDiff(run.Walk.GuideStepMs, now) : 0);
        doneRow.UInt("encounter", encounter->ID).Str("encounter_name", encounter->Name[LOCALE_enUS]).Str("by", "encounter");
        doneRow.Emit();
        AdvanceGuide(bot, run);
    }
}

bool BotDungeonMgr::HumanLeashHolds(Player* bot) const
{
    if (!bot)
        return false;

    // The run's own leash state - the flag `HoldHumanLeash` sets when the hold
    // begins and `ResetHumanLeash` clears when it is over - and never a second
    // measurement of the same distance: the follow layer must be suspended for
    // exactly as long as the leash holds, no longer and no shorter. A bot that has
    // no run here (outside a driven run, or before its first tick in one) is not
    // suspended by anything.
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->Gather.LeashHoldSinceMs != 0;
}

bool BotDungeonMgr::IsFirstGather(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& r = *entry;
    return r.MapId == bot->GetMapId() && !r.Pulls && !r.Wipe && !r.Ending
        && r.Prep.ConjurePlaced.find(bot->GetGUID()) == r.Prep.ConjurePlaced.end();
}

uint32 BotDungeonMgr::PullGatherPhase(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    Run const& r = *entry;
    if (r.MapId != bot->GetMapId() || !r.Pull.WalkGather || !r.Chain.ChainGathering)
        return 0;
    return r.Pull.WalkCollapseMs ? 2 : 1;
}

uint32 BotDungeonMgr::PullStandMs(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    Run const& r = *entry;
    if (r.MapId != bot->GetMapId() || r.Chain.StandKind == ChainStandKind::None || !r.Chain.StandAtMs
        || (!r.Chain.ChainGathering && !r.Chain.ChainFighting))
        return 0;
    return std::max<uint32>(1, getMSTimeDiff(r.Chain.StandAtMs, getMSTime()));
}

bool BotDungeonMgr::PullPackStacked(Player* bot, float yd, float pct) const
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return true;

    Run const& r = *entry;
    if (r.MapId != bot->GetMapId() || !r.Pull.WalkGather || !r.Chain.ChainGathering)
        return true;
    if (!r.Pull.WalkCollapseMs)
        return false;
    Player* const tank = r.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*bot, r.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return true;
    Group const* const group = bot->GetGroup();
    uint32 fighting = 0, near = 0;
    for (ObjectGuid const& guid : r.Pack)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive() || !FightsParty(creature, group))
            continue;
        ++fighting;
        if (tank->GetExactDist2d(creature) <= yd)
            ++near;
    }
    return !fighting || float(near) * 100.0f >= pct * float(fighting);
}

uint32 BotDungeonMgr::PullStandWalkMs(Player* bot) const
{
    if (PullGatherPhase(bot) != 1)
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    Run const& r = *entry;
    if (r.Chain.StandKind != ChainStandKind::Party)
        return 0;
    float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    return uint32(bot->GetExactDist2d(r.Chain.StandPos) / speed * 1000.0f);
}

bool BotDungeonMgr::ConjureOwnsMovement(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& r = *entry;
    if (r.Prep.EntryQuestWalks.count(bot->GetGUID()))
        return !r.Pulls && !r.Wipe && !r.Ending;

    // A take walk ends when the tank leaves the gather (UpdateConjure drops it on the member's next update).
    if (r.Prep.ConjureWalks.count(bot->GetGUID()))
        return !TankLeftGather(bot, r);

    // A placer that still owes its object stands still for the cast.
    if (r.MapId != bot->GetMapId() || r.Pulls || r.Wipe || r.Ending || r.Prep.ConjureTimedOut
        || r.Prep.ConjurePlaced.count(bot->GetGUID()))
        return false;

    return bot->HasSpell(BotIds::CONJURE_REFRESHMENT_SPELL) || bot->HasSpell(BotIds::CREATE_SOULWELL_SPELL);
}

void BotDungeonMgr::UpdateBot(Player* bot, uint32 /*diff*/, bool movementOverridden, bool& mayHoldRunPlace)
{
    BotPerf::Scope const perfScope(BotPerf::Id::DungeonUpdateBot);
    if (!bot || !bot->IsInWorld())
        return;

    Group* const group = bot->GetGroup();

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
            SyncRun(bot, run, now);
        }
    }

    // The guide of the instance map the party is running (once per run): the
    // whole guide-driven branch hangs on it, and a map without one keeps the
    // proximity pack finder.
    {
        BotPerf::Scope const guideScope(BotPerf::Id::DungeonGuide);
        ResolveGuide(bot, run);
        SeedGuideFromBosses(bot, run);
        ApplyStagedGuideStart(bot, run);
    }

    if (!bot->IsAlive())
    {
        // A downed member's run work is the controller's (`BotRecoveryOrders`: the wipe latch, its bound and the
        // corpse's call, read by `BotAI::HandleDungeonDeath`); its own tick still takes it out of an ending run once the
        // last pack is paid, as a party that died mid-ending has no living tick left.
        if (run.Ending)
        {
            FinishLinkedGuideSteps(bot, run, now);
            UpdateEnding(bot, run, now);
        }
        // A bot that dies mid-hop drops the hop with its life.
        ClearNavState(bot->GetGUID());
        return;
    }

    BotPerf::Scope crossScope(BotPerf::Id::DungeonCross);
    // A run with no tank can never pull; past its bound it is left.
    if (UpdateTankless(bot, run, now))
        return;

    // A nav-link hop owns the tick while it is in flight - the
    // straight spline is re-emitted, the march's own point moves are held off,
    // and the hop ends on arrival at the far mouth or on its deadline. It sits
    // after the run's own bookkeeping (`SyncRun` / `ResolveGuide`) and before the
    // wipe cascade, exactly where the march would otherwise begin. A hazard
    // escape or a wipe outranks the hop (it is dropped inside `UpdateCross`),
    // so passing both in lets the mechanic own the tick.
    if (UpdateCross(bot, now, movementOverridden, run))
        return;
    crossScope.Stop();

    // A bot frozen by a chase the pathfinder cannot
    // route never reaches a march emit site, so the crossing is asked here
    // against the target it cannot close on. Only after `UpdateCross` (a hop in
    // flight owns the tick) and before the wipe cascade.
    if (BotPerf::Timed(BotPerf::Id::DungeonStallProbe, [&] { return UpdateStallProbe(bot, run, now, movementOverridden); }))
        return;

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
            UpdateCompletion(bot, run, now);
        }
    }

    // The pack's own book runs *before* anything state-driven: the creature whose
    // death ended the dungeon has to be credited, logged and looted before the
    // party can be taken out from under it.
    {
        BotPerf::Scope const packScope(BotPerf::Id::DungeonPack);
        UpdatePack(bot, run, now);
    }

    BotPerf::Scope tailScope(BotPerf::Id::DungeonTail);
    if (run.Ending)
    {
        FinishLinkedGuideSteps(bot, run, now);
        UpdateEnding(bot, run, now);
        return;
    }

    // The controller's death and wipe recovery (`BotRecoveryOrders`): a member running back along the cleared route, or
    // holding at the regroup point until the party resumes. It owns the member's movement, and holds the puller's pull.
    if (BotPerf::Timed(BotPerf::Id::DungeonWipe, [&] { return BotRecoveryOrders::Execute(*controller, bot, run, now, movementOverridden); }))
        return;

    // An instance hazard with shelters: the member walks into its shelter for the hazard and holds there. The
    // walk owns the member's movement for the tick (the tank's pull and walk wait for it).
    if (UpdateShelter(bot, run, now, movementOverridden))
        return;

    // The party's conjured objects at the run's first gather
    // (place detection for everyone, the take for this member). A take in
    // progress owns the member's movement for the tick.
    if (UpdateEntryQuests(bot, run, now, movementOverridden))
        return;

    // A member that drinks for mana comes stocked with drinks for its level, as a player buys water before a dungeon:
    // its first tick on the map out of combat tops up a short stack once.
    if (!bot->IsInCombat() && bot->IsAlive() && run.Prep.DrinkChecked.insert(bot->GetGUID()).second
        && (sBotRotationMgr->IsPartyHealer(bot) || bot->GetPowerType() == POWER_MANA))
        BotConsumables::SupplyDrinks(bot, BOT_DUNGEON_DRINK_LOW, BOT_DUNGEON_DRINK_STACK);

    // A carried flask goes on out of combat before a pull, as a player drinks one in the raid; at a keystone start only
    // once the party buffs are out.
    if (!bot->IsInCombat() && !BotKeystoneOrders::HoldsConsumables(run, bot->GetMap()))
    {
        uint32& flaskCheck = run.Prep.FlaskCheckMs[bot->GetGUID()];
        if (!flaskCheck || getMSTimeDiff(flaskCheck, now) >= BOT_DUNGEON_FLASK_CHECK_MS)
        {
            flaskCheck = now ? now : 1;
            BotConsumables::UsePrePullConsumables(bot);
        }
    }

    if (BotPerf::Timed(BotPerf::Id::DungeonConjure, [&] { return UpdateConjure(bot, run, now, movementOverridden); }))
        return;

    // The controller's keystone and boon orders of this member (`BotKeystoneOrders`, `BotBoonOrders`).
    if (BotKeystoneOrders::Execute(*controller, bot, run, now, movementOverridden))
        return;
    if (BotBoonOrders::Execute(*controller, bot, run, now, movementOverridden))
        return;

    // The cohesion row is written before the puller acts, so a gate use or a pull in this tick reads
    // after the shape it was decided on (the leash's own end below takes the whole tick: the run has been left and
    // `run` must not be touched again).
    {
        BotPerf::Scope const cohesionScope(BotPerf::Id::DungeonCohesion);
        LogPartyCohesion(bot, run, now);
    }
    tailScope.Stop();

    if (run.Tank == bot->GetGUID())
        if (BotPerf::Timed(BotPerf::Id::DungeonPuller, [&] { return UpdatePuller(bot, run, now, movementOverridden); }))
            return;
}

bool BotDungeonMgr::IsRunFinished(Player* bot) const
{
    return uint8(sLFGMgr->GetState(bot->GetGUID())) == lfg::LFG_STATE_FINISHED_DUNGEON;
}

void BotDungeonMgr::EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy)
{
    run.Ending = true;
    run.End.EndingMs = now ? now : 1;
    run.End.EndingReason = reason;

    // The run's one `run.end` row is written when it closes (`EndRun`: the last kill is credited during the
    // ending phase); the decision is latched here and this row marks the ending phase's start.
    run.End.EndedBy = endedBy;
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "ending").Str("ended_by", run.End.EndedBy)
        .Str("why", reason).UInt("ending_s", uint32(std::max(0, sBotConfig->Dungeon.EndingSeconds)))
        .Emit();
}

void BotDungeonMgr::UpdateEnding(Player* bot, Run& run, uint32 now)
{
    if (run.End.Departed)
        return;

    // The killing blow is credited, logged and looted by `UpdatePack`, the
    // caller's own call, for `Bot.Dungeon.LootSeconds` exactly as for any other
    // pack: `run.Pack` empties when that window is over. Only then does the
    // departure's own grace start.
    if (!run.Pack.empty())
        return;

    uint32 const endingMs = uint32(std::max(0, sBotConfig->Dungeon.EndingSeconds)) * 1000u;
    if (endingMs && now - run.End.EndingMs < endingMs)
        return;

    Group* const group = bot->GetGroup();
    if (!group)
        return;

    ObjectGuid const groupGuid = run.Group;
    uint32 const mapId = run.MapId;

    std::vector<ObjectGuid> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsInWorld() && member->GetMapId() == mapId)
            members.push_back(member->GetGUID());
    }

    if (members.empty())
        return;

    run.End.Departed = true;

    WriteRunEnd(run, EndedReason(run), bot);
    RunBlockRow("leave", bot, run.DungeonId, groupGuid, run.InstanceId).Str("result", "ending_over")
        .Str("why", EndedReason(run)).UInt("members", members.size()).Str("to", "entry").Emit();

    // The departure, reused rather than reinvented: the core's own roll-out
    // (`Group::RemoveMember` -> `LFGMgr::LeaveLfg` + the teleport out, with no
    // deserter), and the return-home path for bots a roll-out
    // left stranded on an instance map (`SendBotOutOfInstance`, which the roll-out
    // itself cannot do for a bot that never entered through an entry point). It is
    // the same path the finder janitor's own teardown uses. `run` must not be
    // touched after this call - a member's next tick may close the run. The reason
    // the run left is its own: a full clear and the finder's completion are not the
    // same thing and the summary must say which one happened.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, members, EndedReason(run));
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
    WriteRunEnd(run, why, bot);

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

void BotDungeonMgr::SyncRun(Player* bot, Run& run, uint32 now)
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
            // The windowed death rate reads the
            // deaths inside `Bot.Dungeon.WipeWindowSeconds`; the new death is
            // recorded and everything that has fallen out of the window is
            // pruned here, so the book never grows past the window's own rate.
            uint32 const deathMs = now ? now : 1;
            run.WipeWatch.DeathTimes.push_back(deathMs);
            int32 const wipeWindowSeconds = sBotConfig->Dungeon.WipeWindowSeconds;
            if (wipeWindowSeconds > 0)
            {
                uint32 const windowMs = uint32(wipeWindowSeconds) * 1000u;
                while (!run.WipeWatch.DeathTimes.empty() && getMSTimeDiff(run.WipeWatch.DeathTimes.front(), deathMs) > windowMs)
                    run.WipeWatch.DeathTimes.pop_front();
            }
            run.Gather.RecoveringSinceMs[member->GetGUID()] = now ? now : 1;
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
            run.Gather.RecoveringSinceMs.erase(member->GetGUID());
            BotEvent("Group", "run", "sync").Bot(member).Str("result", "alive_again").Str("group", run.Group.ToString()).Emit();
        }

        wasAlive = alive;
    }

    // The live roster the wipe test reads: never
    // `run.Deaths`, which is cumulative - a run that has taken three deaths over
    // ten minutes and stands at full health is not wiping.
    run.WipeWatch.MembersOnMap = members;
    run.WipeWatch.DeadOnMap = deadOnMap;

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
        // the party is on this map and awake (see `PartyHoldHolds`), which keeps
        // the party at the landing point instead of marching away from the
        // members who are still on the loading screen. Whether that point is even
        // *safe* is a fact about the entrance coordinate rather than about
        // behaviour, so it is checked and said out loud here.
        run.Entry = true;
        run.Gather.EntrySinceMs = now ? now : 1;

        LogEntryPocket(bot, run);

        RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "open")
            .UInt("timeout_s", uint32(std::max(0, sBotConfig->Dungeon.EntrySettleTimeoutSeconds)))
            .Emit();
    }
}

void BotDungeonMgr::UpdatePack(Player* bot, Run& run, uint32 now)
{
    // The run's kill book always runs, pack or no pack: a
    // run with no committed pack is still in a fight - the assist's own, the fight
    // an event started, the boss that walked into the party - and those kills
    // belong in the book exactly the same. Crediting from the book rather than
    // from `run.Pack` counts a boss the assist picked up.
    ScanKillBook(bot, run, now);
    // The book is the run's: every member ticks it, and the members of one instance tick in turn inside the same
    // map update, so it is credited once per world tick (the game time stamps the tick).
    if (uint32 const tickMs = GameTime::GetGameTimeMS(); run.KillBook.BookCreditTickMs != tickMs || !tickMs)
    {
        run.KillBook.BookCreditTickMs = tickMs;
        BotPerf::Scope const creditScope(BotPerf::Id::DungeonCreditKillBook);
        CreditKillBook(bot, run);
    }
    LootKillBook(bot, run, now);

    if (run.Pack.empty())
        return;

    // The pack's liveness and its clear are the run's: the first member of the world tick refreshes them for all.
    bool const firstInTick = run.Tick.Pack.Claim(GameTime::GetGameTimeMS());
    BotPerf::CountCall(BotPerf::Id::DungeonPackGate, firstInTick);
    if (!firstInTick)
        return;

    // The committed pack's own liveness: it is what the puller's tick and the loot
    // window below are paced on. The pack members are in the book too (they were
    // committed from a scan of the same creatures), so their *kills* are credited
    // by `CreditKillBook` and not here - one book, one credit.
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        // A boss defeated by turning friendly (Nalorakk 246404 ends at 1% as a friend of the party) is out of
        // the fight although alive: kept as alive, the pack never cleared and the run's ending never began.
        run.PackAlive[guid] = creature && creature->IsAlive()
            && !(creature->IsFriendlyTo(bot) && !bot->IsValidAttackTarget(creature));
    }

    bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
        [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });

    if (anyAlive)
        return;

    if (!run.Pull.PackClearedLogged)
    {
        run.Pull.PackClearedLogged = true;
        run.Pull.PackClearedMs = now;
        run.Chain.ChainFighting = false;
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "cleared").UInt("pull_n", run.Pulls)
            .UInt("kills", run.Kills).UInt("deaths", run.Deaths).Emit();
        return;
    }

    // The loot window: the puller holds while the party loots for
    // `Bot.Dungeon.LootSeconds` before the next pull is picked. The looting itself
    // is `LootKillBook`'s, above - it walks every corpse the *book* credited, not
    // only the committed pack's, so a kill the assist made is looted like any
    // other (credit → loot → leave).
    uint32 const lootMs = uint32(std::clamp(sBotConfig->Dungeon.LootSeconds, 0, 300)) * 1000u;
    if (now - run.Pull.PackClearedMs < lootMs)
        return;

    // The pack is looted (or the window is over): the next tick picks the next
    // one, so the party keeps moving deeper into the instance.
    run.Pack.clear();
    run.PackAlive.clear();
    run.Pull.PackClearedLogged = false;
    run.Pull.PackClearedMs = 0;
    run.Pull.PackStartedMs = 0;
}

void BotDungeonMgr::ScanKillBook(Player* bot, Run& run, uint32 now)
{
    if (run.KillBook.BookScanMs && now - run.KillBook.BookScanMs < BOT_DUNGEON_BOOK_SCAN_MS)
        return;

    run.KillBook.BookScanMs = now ? now : 1;

    float const radius = std::max(0.0f, sBotConfig->Dungeon.KillBookRadius);
    if (radius <= 0.0f)
        return;

    // Observed from the party's march anchor, not from this tick's bot: this runs
    // for every member in turn, and the anchor is where the party *is* - the same
    // point `PickNextPack` searches from (a human in the party is the centre).
    Player* anchor = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!anchor || anchor->GetMapId() != run.MapId)
        anchor = bot;

    struct BookScanCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, anchor->GetPositionX(), anchor->GetPositionY(), radius * radius };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(anchor->GetPositionX(), anchor->GetPositionY(), bot->GetMap(), searcher, radius);

    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (!creature)
            continue;

        // First sighting wins: the book keeps the entry and the name the creature
        // had when the party met it, and a creature that changed entry under the
        // party (Stratholme's Dathrohan -> Balnazzar) stays one book row.
        // The book entry is on the creature's `pull.kill` row (`booked`), not a row of its own.
        run.KillBook.Book.emplace(creature->GetGUID(), Run::KillBookState::BookEntry{ creature->GetEntry(), creature->GetName() });
    }
}

void BotDungeonMgr::CreditKillBook(Player* bot, Run& run)
{
    std::vector<ObjectGuid> gone;

    for (std::pair<ObjectGuid const, Run::KillBookState::BookEntry> const& entry : run.KillBook.Book)
    {
        ObjectGuid const guid = entry.first;
        if (run.KillBook.BookCounted.count(guid))
            continue;

        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature)
        {
            // The creature left the world without the party seeing a corpse: nothing
            // to credit and nothing to loot. *Not* credited - crediting a creature
            // the party can no longer see would count a scripted despawn as a kill; a creature that is no longer there is not
            // evidence of a kill, and the book is what the completion reads.
            gone.push_back(guid);
            continue;
        }

        if (creature->IsAlive())
            continue;

        // Once per creature for the whole run: a creature that respawns under the
        // party is reaped again but is still one kill ("831 killed" after three
        // pulls is what counting death *events* reads like).
        run.KillBook.BookCounted.insert(guid);
        ++run.Kills;

        // The guide's own progress: a `kill` step the guide names is done the
        // moment its creature entry dies, whatever pulled it - the guide's own
        // target, a body that walked into the party, or the assist's own pick.
        run.Walk.GuideKilled.insert(creature->GetEntry());

        run.KillBook.Lootable.insert(guid);

        RunRow("pull", "kill", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
            .Str("name", creature->GetName()).Str("guid", guid.ToString()).UInt("spawn_id", creature->GetSpawnId())
            .UInt("kill_n", run.Kills).Bool("booked", true)
            .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end()).Emit();
    }

    for (ObjectGuid const& guid : gone)
    {
        run.KillBook.Book.erase(guid);
        run.KillBook.BookCounted.erase(guid);
    }
}

void BotDungeonMgr::LootKillBook(Player* bot, Run& run, uint32 now)
{
    if (run.KillBook.Lootable.empty())
        return;

    if (run.KillBook.LootScanMs && now - run.KillBook.LootScanMs < BOT_DUNGEON_LOOT_INTERVAL_MS)
        return;

    run.KillBook.LootScanMs = now ? now : 1;

    // The pass is run by whichever member ticked first, and that member is not
    // necessarily the one standing next to the corpse: the looter of each corpse is
    // the nearest *alive* member of the party on the run's map, so a kill the
    // assist's fight left behind is still looted (a socket-less bot's loot is
    // silent - the line below is the only record of it).
    Group* const group = bot->GetGroup();
    std::vector<Player*> members;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member->IsInWorld() && member->IsAlive() && member->GetMapId() == run.MapId)
                members.push_back(member);
        }

    if (members.empty())
        return;

    for (std::set<ObjectGuid>::iterator it = run.KillBook.Lootable.begin(); it != run.KillBook.Lootable.end();)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, *it);
        if (!creature || creature->IsAlive())
        {
            it = run.KillBook.Lootable.erase(it);
            continue;
        }

        // The loot's own gate decides *who* may take a corpse
        // (`Player::isAllowedToLoot` - a group's round-robin owner, a master looter,
        // the loot's own recipient), so every member is offered it, nearest first,
        // and the first the gate lets through takes it. A corpse none of them may
        // take stays in the list until it despawns (and a corpse with no loot at all
        // - The Stockade's trash and its two other bosses carry `LootID = 0` in the
        // shipped data - is simply attempted again until it is gone).
        std::vector<Player*> byDistance = members;
        std::sort(byDistance.begin(), byDistance.end(), [creature](Player* left, Player* right)
        {
            return left->GetDistance(creature) < right->GetDistance(creature);
        });

        Player* looter = nullptr;
        for (Player* const member : byDistance)
            if (sBotLootMgr->LootCreature(member, creature))
            {
                looter = member;
                break;
            }

        if (!looter)
        {
            ++it;
            continue;
        }

        BotEvent("Items", "loot", "looted").Bot(looter).Str("from", "dungeon").UInt("entry", creature->GetEntry())
            .UInt("guid", creature->GetGUID().GetCounter()).Str("name", creature->GetName()).UInt("quest", 0)
            .UInt("item", 0).Emit();
        it = run.KillBook.Lootable.erase(it);
    }
}

bool BotDungeonMgr::FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded) const
{
    outDone = outTotal = outExcluded = 0;

    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    if (!script)
        return false;

    uint32 const encounters = script->GetEncounterCount();
    if (!encounters)
        return false;

    // The reference's own rule (Voidspark's `BotSnapshotBuilder`): "every decided
    // boss is DONE (full clear)", an encounter the script has never decided
    // (`TO_BE_DECIDED`) not being required, and a boss the script *summons*
    // excluded from the count instead of holding the run at "not done" for ever
    // ("a clientless bot squad can never trigger the summon event"). The exclusion
    // list is data here - `world.instance_event_summoned` - not a
    // per-dungeon C++ override, and the count is what the mechanism consumes: a map
    // whose rows do not cover every unkillable encounter simply never reports a
    // full clear, which is the safe direction (the run keeps clearing).
    //
    // A raid finder instance holds one wing of the raid: the encounters of the
    // other wings are never reachable there, and its script holds them shut
    // (`CheckRequiredBosses` false while they are not DONE). Such an encounter is
    // not counted, so the wing's own bosses are the whole count; a wing boss
    // gated on the one before it opens when that one dies, and is counted again
    // from then on.
    bool const wingOnly = instance->IsLFR();
    uint32 decided = 0;
    uint32 done = 0;
    for (uint32 i = 0; i < encounters; ++i)
    {
        EncounterState const state = script->GetBossState(i);
        if (state == TO_BE_DECIDED)
            continue;

        if (wingOnly && state != DONE && !script->CheckRequiredBosses(i))
            continue;

        ++decided;
        if (state == DONE)
            ++done;
    }

    if (!decided)
        return false;

    uint32 excluded = uint32(EventSummoned(bot->GetMapId()).size());
    if (excluded > decided)
        excluded = decided;

    outDone = done;
    outTotal = decided;
    outExcluded = excluded;

    return (decided - done) <= excluded;
}

void BotDungeonMgr::UpdateCompletion(Player* bot, Run& run, uint32 now)
{
    uint32 done = 0;
    uint32 total = 0;
    uint32 excluded = 0;
    bool const reached = FullClear(bot, done, total, excluded);
    run.End.BossDone = done;
    run.End.BossTotal = total;

    // A run with a real player in it is *hers* to end, through the finder's own UI:
    // the completion is still read (it is the run's own book, and the numbers are
    // what the log is for) but the departure is never taken for her - the same gate
    // `IsDrivingRun` applies to a finished state, kept here because this decision
    // is read while the run is still in the `dungeon` state.
    Group* const group = bot->GetGroup();
    if (!group || GroupHasRealPlayer(group))
        return;

    if (reached)
    {
        if (!done)
        {
            // Nothing to clear: every boss encounter this map's script knows is one
            // it summons, so a clientless party can never progress here at all.
            // Named as what it is - the run leaves at once rather than standing in
            // an instance it cannot clear - and the line does not pretend that a
            // full clear happened.
            EnterEnding(bot, run, now, Trinity::StringFormat(
                "every boss encounter this map's instance script knows is one it summons ({} of {}, all event-summoned for "
                "map {}: {}) - a clientless party has nothing it can clear here, so the run leaves at once",
                excluded, total, run.MapId, EventSummonedText(run.MapId)));
            return;
        }

        EnterEnding(bot, run, now, Trinity::StringFormat(
            "the run's own book declared the dungeon a *full clear* - every boss encounter the map's instance script knows "
            "is DONE ({} of {}, the {} the script summons excluded as event-summoned for map {}: {})",
            done, total, excluded, run.MapId, EventSummonedText(run.MapId)));
        return;
    }

    if (!IsRunFinished(bot))
        return;

    // The finder's own completion - the final encounter's killing blow flipped
    // every member to `FINISHED_DUNGEON` - is *not* the decision any more: a run
    // whose final encounter died first keeps clearing until its own full clear. It
    // stays the fallback for a map the run cannot decide, and the clock for the
    // bound below.
    if (!run.End.FinderFinishedMs)
    {
        run.End.FinderFinishedMs = now ? now : 1;

        // A map whose instance script has no boss list cannot be decided by the
        // run at all, so the finder's own completion is the only completion there
        // is - the finder's completion trigger, kept for those maps rather than
        // holding them for ever.
        if (!total)
        {
            EnterEnding(bot, run, now,
                "the finder declared the dungeon complete on its last encounter's killing blow and this map's instance "
                "script carries no boss list, so the finder's own completion is all the run can decide a completion with",
                "finder_complete");
            return;
        }
    }

    if (!run.End.FinderFinishedLogged && total)
    {
        run.End.FinderFinishedLogged = true;
        // The finder's completion while the run's own full clear is not reached does not end the run; it
        // is a drive fact (the run keeps advancing), and its counts go on the run's `run.end` too.
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "finder_complete").UInt("done", done)
            .UInt("total", total).UInt("excluded", excluded).Emit();
    }

    uint32 const graceMs = uint32(std::max(0, sBotConfig->Dungeon.CompletionGraceSeconds)) * 1000u;
    if (!graceMs || !run.End.FinderFinishedMs || now - run.End.FinderFinishedMs < graceMs)
        return;

    EnterEnding(bot, run, now, Trinity::StringFormat(
        "the finder declared the dungeon complete on its last encounter's killing blow and the run kept clearing for {} s "
        "without reaching its own full clear - {} of {} boss encounter(s) done on map {} ({} excluded as event-summoned: {}) "
        "- so the party leaves rather than holding the instance (Bot.Dungeon.CompletionGraceSeconds)",
        graceMs / 1000, done, total, run.MapId, excluded, EventSummonedText(run.MapId)), "finder_complete");
}

void BotDungeonMgr::ClearNavState(ObjectGuid guid)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    // One place owns the per-bot nav state, so every path a bot
    // leaves its run by drops all of it. A hop left behind would keep
    // `IsCrossing()` true for good - `BotAI::UpdateInstanceParty` returns early on
    // it, so the bot would never follow again in any later instance, and
    // `TryNavLinkCross` would refuse it "one hop at a time" for ever.
    _navHops.erase(guid);
    _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
    _navLinkCooldown.erase(guid);
    _navProbeMs.erase(guid);
    _navApproach.erase(guid);
    _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
    _navApproachProbeMs.erase(guid);
    _navStall.erase(guid);
}

void BotDungeonMgr::EmitRunLeave(Player* bot, Run const& run) const
{
    RunBlockRow("leave", bot, run.DungeonId, run.Group, run.InstanceId).Str("result", "left_run").Str("to", "map")
        .UInt("to_map", bot->GetMapId()).Emit();
}

std::string const& BotDungeonMgr::EndedReason(Run const& run)
{
    static std::string const generic = BOT_DUNGEON_ENDED_COMPLETE;
    return run.End.EndingReason.empty() ? generic : run.End.EndingReason;
}

void BotDungeonMgr::WriteRunEnd(Run& run, std::string const& why, Player* by)
{
    if (run.End.EndWritten)
        return;
    run.End.EndWritten = true;

    // One `run.end` per run, written by the member whose tick ended it (no bot when the sweep closes it). `ended_by`
    // is the decision latched where the end was decided; a run that closed with none latched lost its party.
    uint32 const ranSeconds = run.StartedMs ? getMSTimeDiff(run.StartedMs, getMSTime()) / 1000 : 0;
    RunBlockRow("end", by, run.DungeonId, run.Group, run.InstanceId)
        .Str("ended_by", run.End.EndedBy.empty() ? (run.Ending ? "finished" : "party_gone") : run.End.EndedBy)
        .Str("why", why).UInt("pulls", run.Pulls).UInt("deaths", run.Deaths).UInt("seconds", ranSeconds)
        .UInt("killed", run.Kills).UInt("done", run.End.BossDone).UInt("total", run.End.BossTotal)
        .UInt("wipes", run.WipeWatch.WipeRecoveries).Emit();
}

void BotDungeonMgr::StopBot(ObjectGuid guid)
{
    // A bot that logs out mid-hop drops its nav-link state
    // (the hop, the cooldown, the probe clock, the stall sample) with its run.
    ClearNavState(guid);

    BotInstanceController::LeaveRun(guid, ObjectAccessor::FindConnectedPlayer(guid));
}

std::size_t BotDungeonMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::size_t left = 0;
    left += sBotMgr->GetInstanceRegistry().CountBot(guid);
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForBot(guid))
    {
        std::size_t chatKept = 0;
        controller->CountBotState(guid, chatKept);
        kept += chatKept;
    }
    {
        std::lock_guard<std::mutex> stagedLock(_stagedStartMutex);
        kept += _stagedStarts.size();
    }
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    left += _navHops.count(guid) + _navLinkCooldown.count(guid) + _navProbeMs.count(guid) + _navApproach.count(guid)
        + _navApproachProbeMs.count(guid) + _navStall.count(guid);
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
        for (std::pair<ObjectGuid const, Run> const& entry : controller->Runs)
        {
            Run const& run = entry.second;

            RunStatus line;
            line.Group = run.Group;
            line.MapId = run.MapId;
            line.DungeonId = run.DungeonId;
            line.Pulls = run.Pulls;
            line.Kills = run.Kills;
            line.Deaths = run.Deaths;
            line.Members = uint32(run.Alive.size());
            // A healers' hold, or the death and wipe recovery (a member running back, the party regrouping), waits.
            line.Holding = run.Prep.HealerHoldSinceMs != 0 || run.Recovery.Active;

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

                if (BotGuideStep const* step = CurrentGuideStep(run))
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
