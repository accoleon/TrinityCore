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

#include "BotAssistRules.h"
#include "BotBoonOrders.h"
#include "BotCompletionOrders.h"
#include "BotGuideWalkOrders.h"
#include "BotHazardMgr.h"
#include "BotTankOrders.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotBossFloorOrders.h"
#include "BotChainValues.h"
#include "BotConfig.h"
#include "BotEncounterBoss.h"
#include "BotForcesOrders.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGateOrders.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPerf.h"
#include "BotPrepOrders.h"
#include "BotPullChainOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotPullerOrders.h"
#include "BotCarryOrders.h"
#include "BotPassageOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproachOrders.h"
#include "BotSteer.h"
#include "BotWakeGate.h"

using BotOrder::Order;
using BotOrder::OrderKind;
using BotOrder::OrderState;
using BotOrder::Reason;
using BotPullerRules::Picker;

namespace
{
    /// How often `EndFlagged` looks at the party's combat.
    constexpr uint32 FLAGGED_LOOK_MS = 500;

    /// A closed pull order is kept this long.
    constexpr uint32 KEEP_MS = 10000;

    constexpr float BOT_DUNGEON_TRAIL_STEP_YD = 3.0f;
    constexpr size_t BOT_DUNGEON_TRAIL_POINTS = 24;

    /// How often the puller re-reads the next boss of the guide for the cooldown reserve.
    constexpr uint32 BOT_DUNGEON_NEXT_BOSS_REFRESH_MS = 2000;
    /// The reach the next boss's live creature is searched in round the puller.
    constexpr float BOT_DUNGEON_NEXT_BOSS_SEARCH_YD = 400.0f;

    /// The tank `BotShelterOrders::LeaveHolds` holds walks on to the shelter nearer to its pack. False: it stands.
    bool WalksToShelter(Player* tank, bool movementOverridden)
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (movementOverridden || !BotShelterOrders::WalkOnSpot(tank, x, y, z))
            return false;
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "dungeon_shelter_on"))
            BotSteer::MoveTo(tank, x, y, z, "dungeon_shelter_on");
        return true;
    }

    /// The counts as a JSON object, `{"max_engaged":12,...}`.
    std::string PullRefusalJson(std::map<std::string, uint32> const& counts)
    {
        std::string json = "{";
        for (std::pair<std::string const, uint32> const& count : counts)
            json += Trinity::StringFormat("{}{}:{}", json.size() > 1 ? "," : "", BotEvent::Quote(count.first), count.second);
        return json + "}";
    }
}


bool BotPullerOrders::UpdatePuller(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (!PullerPrelude(controller, bot, run, now))
        return false;

    if (!run.Pack.empty())
        return PullerFightPack(controller, bot, run, now, movementOverridden);

    if (PullerPrePickHolds(controller, bot, run, now, movementOverridden))
    {
        run.Pull.OverlapHeld = "pre_pick";
        return false;
    }

    PullPick pick;
    run.Pull.OverlapHeld = "walk";
    if (std::optional<bool> const result = PullerPick(controller, bot, run, now, movementOverridden, pick))
        return *result;

    return PullerCommit(controller, bot, run, now, movementOverridden, pick);
}

void BotPullerOrders::AnchorForPick(Player* tank, bool movementOverridden)
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!BotShelterOrders::WalkOnSpot(tank, x, y, z))
        HoldAnchor(tank, movementOverridden);
}

bool BotPullerOrders::PullerPrelude(BotInstanceController& controller, Player* bot, Run& run, uint32 now)
{
    Party& party = PartyOf(controller, run);
    if (run.Chain.ChainGathering && (!bot->IsAlive() || run.Wipe || run.Ending || run.Pack.empty()))
        BotPullChainOrders::End(bot, run, now, !bot->IsAlive() ? "tank_dead" : run.Wipe ? "wipe" : run.Ending ? "ending" : "pack_gone");

    if (!bot->IsAlive())
    {
        run.Pull.PackLastTickMs = 0;
        return false;
    }

    // The pull does not restart the wipe. While the party is
    // regrouping, the run opens no new pack, does not re-open the one it lost, and
    // does not let the close-in watchdog tear the pulled pack's book down (that
    // would lose the pull it has already paid for). `BotRecoveryOrders` owns the
    // members' movement; 0204's rule still holds one level up - a corpse that is
    // not coming back must not hold the run for good - because the wipe itself is
    // bounded (`Bot.Dungeon.WipeRecoverySeconds` / `WipeMaxRecoveries`) and the
    // run *ends* when the bound is spent.
    if (run.Wipe)
    {
        // The wipe's duration is not time the party spent not
        // fighting the pack; the close-in clock restarts its tick stamp on return.
        BotInstanceLog::Because("wipe_regroup");
        run.Pull.PackLastTickMs = 0;
        return false;
    }

    // A creature that starts attacking a member writes one Group.pull.engaged row: when each pack member joined the fight.
    if (Group* const group = bot->GetGroup())
    {
        bool any = false;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || creature->IsControlledByPlayer())
                    continue;
                any = true;
                if (!party.EngagedSeen.insert(creature->GetGUID()).second)
                    continue;
                RunRow("pull", "engaged", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
                    .Str("name", creature->GetName()).UInt("spawn_id", uint32(creature->GetSpawnId()))
                    .Str("guid", creature->GetGUID().ToString()).Str("victim", member->GetName())
                    .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
            }
        }
        if (!any)
            party.EngagedSeen.clear();
    }

    // The trash still alive round a guide order's boss as its encounter goes in progress, once per order.
    if (run.Guided && run.Guide)
        if (BotGuideStep const* const killStep = BotGuideWalkOrders::CurrentGuideStep(run))
            if (killStep->Action == BotGuideAction::Kill && party.BossPullTrashOrder != killStep->Order)
            {
                if (KillStepBossState(bot, run, *killStep) == uint32(IN_PROGRESS))
                {
                    party.BossPullTrashOrder = killStep->Order;
                    bool const point = killStep->HasWorldCoordinate && killStep->InstanceMap == run.MapId;
                    LogBossPullTrash(controller, bot, run, *killStep, point ? killStep->WorldX : bot->GetPositionX(),
                        point ? killStep->WorldY : bot->GetPositionY(), bot->GetPositionZ());
                }
            }

    // The next boss of the guide, for the members' cooldown reserve (`NextBossOf`).
    if (run.Guided && run.Guide && (!run.Pull.NextBossRefreshMs || getMSTimeDiff(run.Pull.NextBossRefreshMs, now) >= BOT_DUNGEON_NEXT_BOSS_REFRESH_MS))
    {
        run.Pull.NextBossRefreshMs = now ? now : 1;
        run.Pull.NextBossKnown = false;
        run.Pull.NextBossHasPoint = false;
        run.Pull.NextBossEntry = 0;
        if (BotGuideStep const* const current = BotGuideWalkOrders::CurrentGuideStep(run))
            for (BotGuideStep const& step : run.Guide->Steps)
            {
                if (step.Order < current->Order || step.Action != BotGuideAction::Kill || !step.NpcId)
                    continue;
                uint32 const state = KillStepBossState(bot, run, step);
                if (state == uint32(TO_BE_DECIDED) || state == uint32(DONE))
                    continue;
                run.Pull.NextBossKnown = true;
                run.Pull.NextBossEntry = step.NpcId;
                if (Creature const* const live = bot->FindNearestCreature(step.NpcId, BOT_DUNGEON_NEXT_BOSS_SEARCH_YD))
                {
                    run.Pull.NextBossHasPoint = true;
                    run.Pull.NextBossX = live->GetPositionX();
                    run.Pull.NextBossY = live->GetPositionY();
                }
                else if (step.HasWorldCoordinate && step.InstanceMap == run.MapId)
                {
                    run.Pull.NextBossHasPoint = true;
                    run.Pull.NextBossX = step.WorldX;
                    run.Pull.NextBossY = step.WorldY;
                }
                break;
            }
    }

    // The tank's trail out of combat, the hold spot's candidates behind the next pull point.
    if (!bot->IsInCombat() && bot->GetMapId() == run.MapId && !bot->HasUnitState(UNIT_STATE_JUMPING))
    {
        std::array<float, 3> const here{ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        if (run.Trail.empty() || bot->GetExactDist(run.Trail.back()[0], run.Trail.back()[1], run.Trail.back()[2]) >= BOT_DUNGEON_TRAIL_STEP_YD)
        {
            run.Trail.push_back(here);
            while (run.Trail.size() > BOT_DUNGEON_TRAIL_POINTS)
                run.Trail.pop_front();
        }
    }

    return true;
}

bool BotPullerOrders::PullerFightPack(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    Party& party = PartyOf(controller, run);
    // A pack being fought or looted is not a stuck walk.
    // The guide's give-up watchdog (`Bot.Dungeon.GuideWalkTimeoutSeconds`)
    // measures the walk's progress, and a guided walk now stops to clear
    // what stands on its way - the time those pulls take must not read as a
    // point the party cannot get closer to.
    if (run.Guided)
        run.Walk.GuideProgressMs = now;

    // A pack is being fought or looted. `run.Pull.PackClearedLogged` says the
    // loot window is on: the puller holds where it is.
    if (run.Pull.PackClearedLogged)
    {
        BotInstanceLog::Because("loot");
        return false;
    }
    if (run.Chain.ChainGathering)
        BotInstanceLog::Else("gather");
    else if (run.Chain.StandAtMs)
        BotInstanceLog::Else("gather_stand");

    bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
        [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });
    if (!anyAlive)
        return false;

    // After a wipe regroup the committed pack is re-opened, not picked: the healers' hold runs here first, once
    // (it ends at once when a member is in combat). The hold is not time the party spent not fighting the pack.
    if (BotPrepOrders::ReopenHolds(controller, bot, run, now, movementOverridden))
    {
        run.Pull.PackLastTickMs = 0;
        return false;
    }

    // The carry lane deferred the pack behind a carry (`BotCarryOrders`: the walk to it has no way round a creature that
    // waits for its carry boss): no creature of it fights the party and every living one waits, so the pack is let go
    // until the lane releases it.
    uint32 carryWaiting = 0;
    uint32 carryOther = 0;
    if (!bot->IsInCombat() && !run.Carry.Waiting.empty())
        for (auto const& [guid, alive] : run.PackAlive)
            if (Creature* const creature = alive ? ObjectAccessor::GetCreature(*bot, guid) : nullptr; creature && creature->IsAlive())
                ++(BotCarryOrders::Waits(run, creature) && !BotWakeGate::FightsParty(creature, bot->GetGroup()) ? carryWaiting : carryOther);
    if (BotPullerRules::CarryDefers(carryWaiting, carryOther))
    {
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", "carry_waits")
            .UInt("waiting", carryWaiting).Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0).Emit();
        LetGo(controller, run, OrderState::Cancelled, Reason::OtherOrder, now);
        return false;
    }

    // Every member left standing is one the puller dropped as unreachable and never engaged
    // (`BotAI::DropUnreachableUnengaged`): the pack is given up on now, not after the close-in timeout.
    if (std::all_of(run.PackAlive.begin(), run.PackAlive.end(), [bot](std::pair<ObjectGuid const, bool> const& entry)
        { return !entry.second || BotAI::HoldsUnreachable(bot, entry.first); }))
    {
        Creature* const left = [&]() -> Creature*
        {
            for (auto const& [guid, alive] : run.PackAlive)
                if (alive)
                    if (Creature* const creature = ObjectAccessor::GetCreature(*bot, guid))
                        return creature;
            return nullptr;
        }();
        BotEvent row = RunRow("pull", "pull", bot, run.Group, run.InstanceId);
        row.Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", "unreachable")
            .Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0);
        if (left)
            row.UInt("entry", left->GetEntry()).Str("name", left->GetName()).Real("distance", bot->GetDistance(left));
        row.Emit();

        for (auto const& [guid, alive] : run.PackAlive)
            if (alive && party.PullSkip.insert(guid).second)
                if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                    RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                        .Str("name", member->GetName()).UInt("guide_step", run.Walk.GuideClockOrder)
                        .Str("reason", "unreachable").Emit();

        DropOpening(bot, run);
        LetGo(controller, run, OrderState::Cancelled, Reason::TargetGone, now);
        return false;
    }

    // The controller's walk plan of the pull (`BotPullApproachOrders`) owns the puller before the close-in watchdog and
    // the re-open below: its legs walk round what the pull does not take, open the pull, and on a chained pull draw
    // each creature of the gather. The plan is bounded by itself.
    if (run.Pull.Walk != Run::PullState::WalkPlanState::None)
        if (BotPullApproachOrders::Execute(controller, bot, run, now, movementOverridden))
        {
            run.Pull.PackIdleMs = 0;
            run.Pull.PackLastTickMs = now;
            return false;
        }

    // The close-in watchdog: the puller has to be *in* the fight by now. A
    // pack it never reaches (a mob behind a wall, a navmesh that changed
    // under the pull) would otherwise hold the run for ever, with the puller
    // chasing a point its pathfinder keeps refusing - the exact shape the
    // first flat-distance pick produced. The pack is given up on, named, and
    // the puller picks the next one.
    uint32 const timeoutMs = uint32(std::max(0, sBotConfig->Dungeon.PullTimeoutSeconds)) * 1000u;

    // The fight the party is in is not the pack it committed to.
    // Creatures are fighting the party (at `Bot.Dungeon.PullMaxEngaged`) and
    // none of them is a member of the pack: the puller's walk to the pack met
    // another group, or a patrol walked in. The pack is let go, so the next
    // tick's engaged pick makes the creatures that are fighting the party the
    // pull - the puller turns to them instead of dragging the fight on toward
    // a pack it has not reached.
    {
        PullDensity const live = MeasurePullDensity(bot, run);
        NoteAdds(bot, run, live);
        if (BotPullerRules::EngagedElsewhere(live.Engaged, live.MaxEngaged, std::any_of(run.Pack.begin(), run.Pack.end(),
                [&live](ObjectGuid const& guid) { return live.EngagedGuids.count(guid) != 0; })))
        {
            Creature* const nearest = NearestAlivePackMember(bot, run);
            RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("why", "engaged_elsewhere")
                .UInt("pull_n", run.Pulls).Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0)
                .UInt("engaged", live.Engaged).UInt("entry", nearest ? nearest->GetEntry() : 0)
                .Str("name", nearest ? nearest->GetName() : std::string())
                .Real("distance", nearest ? bot->GetDistance(nearest) : 0.0f).Emit();

            DropOpening(bot, run);
            LetGo(controller, run, OrderState::Cancelled, Reason::Busy, now);
            return false;
        }
    }

    // One clock, measuring "the party has not fought this
    // pack". Melee range was the wrong test: a tank that stepped back, dodged a
    // hazard or switched target in a fight past the timeout lost the pack it
    // was fighting, and the puller then picked it (or a neighbour) again. The
    // clock is reset only by progress on the pack (a member lost health or
    // died since the last tick), not by combat flags: the pull's own
    // Attack / SetInCombatWith made those true from the first tick. It holds
    // while the party assist keeps the puller on a live creature outside the
    // pack (it is fighting, just not this pack), and while the party shelters from an instance hazard (it comes
    // back to the pack when the hazard has passed).
    if (timeoutMs && run.Pull.PackStartedMs)
    {
        uint32 const dt = run.Pull.PackLastTickMs ? now - run.Pull.PackLastTickMs : 0;
        run.Pull.PackLastTickMs = now;

        // Progress on the pack: a member's health lower than at the previous
        // tick, or a member that died since (`PackAlive` flipped, or it no
        // longer resolves after being alive). A heal back to full (an evade)
        // is not progress; the stored value follows it so the next drop counts.
        bool engaged = false;
        for (ObjectGuid const& guid : run.Pack)
        {
            auto const prevIt = run.Pull.PackHealth.find(guid);
            uint64 const prev = prevIt != run.Pull.PackHealth.end() ? prevIt->second : 0;
            Creature* const member = ObjectAccessor::GetCreature(*bot, guid);
            if (member)
            {
                // Damage the creature takes outside combat is no fight: a player in GM mode deals it and starts
                // none (`CombatManager::CanBeginCombat`), and the creature regenerates it.
                uint64 const hp = member->IsAlive() ? member->GetHealth() : 0;
                if (BotPullerRules::HurtInFight(prev, hp, member->IsInCombat()))
                    engaged = true;
                run.Pull.PackHealth[guid] = hp;
            }
            else
            {
                auto const aliveIt = run.PackAlive.find(guid);
                if (prev > 0 && aliveIt != run.PackAlive.end() && !aliveIt->second)
                {
                    engaged = true;
                    run.Pull.PackHealth[guid] = 0;
                }
            }
        }

        Unit* const victim = bot->GetVictim();
        bool const elsewhere = victim && victim->IsAlive() && BotAI::PartyAssistHoldsTarget(bot)
            && std::find(run.Pack.begin(), run.Pack.end(), victim->GetGUID()) == run.Pack.end();

        run.Pull.PackEngaged = run.Pull.PackEngaged || engaged;
        run.Pull.PackIdleMs = BotPullerRules::IdleAfter(run.Pull.PackIdleMs, dt, engaged, elsewhere, BotShelterOrders::PartySeeks(bot));

        if (run.Pull.PackIdleMs >= timeoutMs)
        {
            Creature* const nearest = NearestAlivePackMember(bot, run);
            char const* const reason = BotPullerRules::IdleReason(nearest != nullptr, run.Pull.PackEngaged);

            BotEvent row = RunRow("pull", "pull", bot, run.Group, run.InstanceId);
            row.Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", reason)
                .Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0);
            if (nearest)
                row.UInt("entry", nearest->GetEntry()).Str("name", nearest->GetName()).Real("distance", bot->GetDistance(nearest));
            row.Emit();

            if (run.Pull.PackRanged)
                for (ObjectGuid const& guid : run.Pack)
                    if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid); member && member->IsAlive())
                        TC_LOG_INFO("bots", "Bot '{}' ranged pull given up ({}, {:.1f} s): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f})",
                            bot->GetName(), reason, (now - run.Pull.PackStartedMs) / 1000.0, member->GetEntry(), member->GetName(),
                            member->GetSpawnId(), member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());

            // A walk-clear pack given up on is not picked
            // again for this guide step, once per creature.
            if (run.Pull.PackWalkClear)
                for (ObjectGuid const& guid : run.Pack)
                {
                    if (!party.PullSkip.insert(guid).second)
                        continue;
                    if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                        RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                            .Str("name", member->GetName()).UInt("guide_step", run.Walk.GuideClockOrder)
                            .Str("reason", reason).Emit();
                }

            DropOpening(bot, run);
            LetGo(controller, run, OrderState::Missed, Reason::NoOutcome, now);
            return false;
        }
    }

    // Nobody is fighting the pack any more (the assist dropped it - a flee,
    // a leash, or the tank's own target died): re-open on the nearest member
    // that is still standing, so a pulled pack is never left half done.
    // While the tank's party assist holds a living target it owns the tank's
    // victim: a re-open here would swap it back to the nearest pack member and
    // the rotation, which casts on the victim, would never reach the pick.
    if (BotAI::PartyAssistHoldsTarget(bot))
        return false;

    // A ranged pull is fought where the party stands: the tank does not walk to its creature (the pack's idle
    // timeout above gives it up when it never comes).
    if (run.Pull.PackRanged)
    {
        if (party.RangedPullWalking)
            RangedPullWalkStep(controller, bot, run);
        return false;
    }

    if (!PartyFightingPack(bot, run))
    {
        if (Creature* const target = NearestAlivePackMember(bot, run))
            OpenOn(bot, target, movementOverridden);
        return false;
    }

    if (!movementOverridden)
        if (Creature* const target = NearestAlivePackMember(bot, run))
            OpenOn(bot, target, false);

    return false;
}

bool BotPullerOrders::PullerPrePickHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // Before the run's first pull, the party waits (bounded)
    // for its placers to put down their Refreshment Table / Soulwell and for the
    // gathered members to take from them, then for the members that owe an
    // entry quest - the walk and the pull alike.
    if (BotPrepOrders::FirstGatherHolds(controller, bot, run, now, movementOverridden))
        return true;

    // Between pulls (the first, after a kill and after a wipe regroup alike) a keystone party goes on while its healer drinks behind it,
    // and waits at the next draw (`BotPrepOrders::RestHolds`). Any other party waits here, bounded, for its healers to stand at their
    // rotation row's `ready` line: a raid that pulls the next boss with its healers at a quarter of their mana loses it.
    if (BotPrepOrders::HealersHold(controller, bot, run, now, movementOverridden, /*goesOn=*/true))
        return true;

    // While the party shelters from an instance hazard the tank opens no pack and does not walk on; the fight it is
    // in goes on from the shelter (`TankHoldsSpot`).
    if (BotShelterOrders::Seeking(bot))
    {
        BotInstanceLog::Because("shelter");
        if (run.Guided)
            run.Walk.GuideProgressMs = now;
        return true;
    }

    // A boss the guide walks into (its encounter starts on its aggro radius, The Twin Fangs) gets its pre-pull phase
    // before the walk reaches it.
    return BotPrepOrders::WalkInHolds(controller, bot, run, now, movementOverridden);
}

/// The run's throttled "held" row, shared by the proximity finder's hold and
/// the guided walk's density hold.
void BotPullerOrders::EmitPullHeld(BotInstanceController& controller, Player* bot, Run& run, uint32 now, PullDensity const& density, char const* why,
    char const* heldBy, float range)
{
    BotInstanceLog::Because(why);
    Party& party = PartyOf(controller, run);
    if (party.NoPackLogMs && getMSTimeDiff(party.NoPackLogMs, now) < BOT_DUNGEON_HOLD_RELOG_MS)
        return;

    party.NoPackLogMs = now;

    // "no fightable creature in range" is no longer the
    // only way to hold. When the candidates were there and the *density
    // gate* refused them all, the line says so - otherwise a run that is
    // simply too hurt, or already fighting three things, would read as an
    // empty room.
    // The `passes over` refusals counted since the last pull row go on this one.
    RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held")
        .Str("why", why).Str("picker", heldBy).Real("range", range)
        .UInt("engaged", density.Engaged).Real("puller_hp_pct", density.HealthPct)
        .Json("refused", PullRefusalJson(party.PullRefused)).Emit();
    party.PullRefused.clear();
}

/// A boss pull waits while its room holds a pack the density gate refuses, for at most
/// `Bot.Dungeon.PullTimeoutSeconds`; after that the boss is pulled with the room as it stands.
bool BotPullerOrders::BossRoomHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullDensity const& density)
{
    Party& party = PartyOf(controller, run);
    uint32 const holdMs = uint32(std::max(0, sBotConfig->Dungeon.PullTimeoutSeconds)) * 1000u;
    BotPullerRules::HoldStep const step = BotPullerRules::StepHold(party.BossRoomHold, now, holdMs, /*zeroHolds=*/false);
    if (step == BotPullerRules::HoldStep::GiveUp)
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "boss_room")
            .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(party.BossRoomHold.SinceMs, now) / 1000.0).Emit();
    if (step != BotPullerRules::HoldStep::Hold)
        return false;

    if (run.Guided)
        run.Walk.GuideProgressMs = now;
    HoldAnchor(bot, movementOverridden);
    EmitPullHeld(controller, bot, run, now, density, "density", "boss_room", 0.0f);
    return true;
}

std::optional<bool> BotPullerOrders::PullerPick(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    Party& party = PartyOf(controller, run);
    float const pullRangeYards = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    uint32 const pullRange = uint32(pullRangeYards);

    // No pack: pick the next one.
    std::vector<ObjectGuid>& pack = pick.Pack;
    Creature*& target = pick.Target;
    // Which pull path chose `target` (the pull row's `picker`): the guide's own
    // target, the guided walk's clear-the-way pick, or the proximity finder.
    BotPullerRules::Picker& picker = pick.Picker;
    party.PackLinked = 0;
    party.PackLinkedPuller = 0;

    // The density gate's own measurement, taken once per pull
    // decision. Both paths below (the guide's target and the proximity finder)
    // ask the same `PullDensity` about their own candidate, so the run has one
    // pass-over rule whatever picked the candidate.
    pick.Density = MeasurePullDensity(bot, run);
    PullDensity const& density = pick.Density;


    // One pack at a time. While creatures are still fighting the
    // party (at `Bot.Dungeon.PullMaxEngaged`) the run neither opens a new pack
    // nor walks on: the next pull is one of the creatures already fighting it
    // (the rest of the last pack, a group the walk met, a patrol that walked in),
    // and with none of them one the puller can open on - out of reach, out of
    // range - the guide walk, the walk clear and the route all hold, so the
    // party finishes the fight where it stands before it advances. The hold is
    // bounded by `Bot.Dungeon.PullTimeoutSeconds`: a creature that fights the
    // party from where nobody can reach it must not hold the run for good.
    // A party fighting is not stuck: the guide walk's progress clock runs from the end of the fight, so the trash
    // the walk clears on the way does not use up the step's walk timeout.
    if (run.Guided && density.Engaged)
        run.Walk.GuideProgressMs = now;

    if (BotPullerRules::EngagedOnly(density.Engaged, density.MaxEngaged))
    {
        target = PickNextPack(controller, bot, run, density, pack, pullRangeYards, /*onTheWay=*/false, nullptr, /*engagedOnly=*/true);
        if (target)
        {
            picker = Picker::Engaged;
            // The engaged pull commits to every creature fighting the party, not
            // only the linked pack of the one it opens on: the fight it finishes
            // before the walk goes on is all of them.
            for (ObjectGuid const& guid : density.EngagedGuids)
                if (std::find(pack.begin(), pack.end(), guid) == pack.end())
                    pack.push_back(guid);
        }
        else if (BotCrossOrders::IsCrossing(bot))
            return false;
        else
        {
            uint32 const holdMs = uint32(std::max(0, sBotConfig->Dungeon.PullTimeoutSeconds)) * 1000u;
            BotPullerRules::HoldStep const step = BotPullerRules::StepHold(party.EngagedHold, now, holdMs, /*zeroHolds=*/true);
            if (step == BotPullerRules::HoldStep::Hold)
            {
                // The party is fighting, not stuck: the guide walk's progress
                // clock is kept, as it is for a pack in hand.
                if (run.Guided)
                    run.Walk.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                EmitPullHeld(controller, bot, run, now, density, "engaged", "engaged", pullRangeYards);
                return false;
            }

            if (step == BotPullerRules::HoldStep::GiveUp)
            {
                RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "engaged")
                    .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(party.EngagedHold.SinceMs, now) / 1000.0).Emit();
            }
        }
    }
    else
    {
        party.EngagedHold = {};
    }

    // A guided run takes its next step - and then
    // its next target - from the compiled dungeon guide. The party walks to the
    // step's own point (the coordinate the compiler resolved onto this instance
    // map) and pulls the creature the step names; a step that names none, or one
    // no spawn of which is in range, falls through to the proximity picker, so a
    // guide step can never stop the run dead.
    if (!target && run.Guided)
        if (std::optional<bool> const result = PullerGuideWalk(controller, bot, run, now, movementOverridden, pick))
            return result;

    if (!target)
    {
        target = PickNextPack(controller, bot, run, density, pack, pullRangeYards);
        if (target)
            picker = Picker::Proximity;

        // An encounter boss the proximity finder heads waits for its room as a guide head does (`PickGuideTarget`).
        if (target && IsEncounterBoss(target))
        {
            std::vector<ObjectGuid> roomPack;
            bool refused = false;
            if (Creature* trash = PickBossRoomTrash(controller, bot, run, target, pack, density, roomPack, refused))
            {
                target = trash;
                pack = std::move(roomPack);
                picker = Picker::BossRoom;
            }
            else if (refused && BossRoomHolds(controller, bot, run, now, movementOverridden, density))
                return false;
        }
    }

    // Route fallback: with no compiled guide order left -
    // the guide is exhausted, or the map has none - and no fightable creature
    // within `Bot.Dungeon.PullRange`, the run advances along the instance route
    // instead of holding where it stands. Once a hostile comes within the pull
    // range, the proximity picker above takes over again. The key's off arm
    // (Bot.Dungeon.Route.Enabled = 0) skips this entirely and keeps the plain
    // hold. A `nopath` commit inside `PickNextPack` above owns the tick:
    // with `IsCrossing(bot)` true the fallback is skipped so it cannot emit its
    // own `MovePoint` over the hop's just-installed spline.
    bool leftRun = false;
    if (!target && !BotCrossOrders::IsCrossing(bot) && !BotGuideWalkOrders::CurrentGuideStep(run) && BotGuideWalkOrders::RouteFallbackEnabled()
        && BotGuideWalkOrders::AdvanceRoute(controller, bot, run, now, movementOverridden, leftRun))
        return leftRun;

    if (!target)
    {
        EmitPullHeld(controller, bot, run, now, density, density.Refused ? "density" : "no_candidate", "proximity", float(pullRange));
        return false;
    }

    return std::nullopt;
}

std::optional<bool> BotPullerOrders::PullerGuideWalk(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    Party& party = PartyOf(controller, run);
    Creature*& target = pick.Target;
    std::vector<ObjectGuid>& pack = pick.Pack;
    BotPullerRules::Picker& picker = pick.Picker;
    PullDensity const& density = pick.Density;
    float const walkClearRange = std::max(0.0f, sBotConfig->Dungeon.WalkClearRange);

    BotGuideStep const* const step = BotGuideWalkOrders::OpenGuideStep(bot, run, now);
    if (party.SkipOrder != run.Walk.GuideClockOrder)
    {
        party.SkipOrder = run.Walk.GuideClockOrder;
        party.PullSkip.clear();
    }
    if (!step)
    {
        // The guide's bosses are dead: what gives the missing enemy forces is pulled from the route.
        if (!BotForcesOrders::GoesOn(controller, run, bot))
            return std::nullopt;
        switch (BotPrepOrders::PartyHolds(controller, bot, run, now, /*beforeWalk=*/true, movementOverridden))
        {
            case BotPrepOrders::Decision::Advance:
                break;
            case BotPrepOrders::Decision::Hold:
                BotInstanceLog::Because("party");
                return false;
            case BotPrepOrders::Decision::Left:
                return true;
        }
        uint32 refused = 0;
        if (!BotCrossOrders::IsCrossing(bot))
            target = PickRoutePull(controller, bot, run, density, pack, refused);
        if (target)
        {
            AnchorForPick(bot, movementOverridden);
            picker = Picker::Route;
            return std::nullopt;
        }
        BotInstanceLog::Because("forces");
        if (!BotCrossOrders::IsCrossing(bot))
            HoldAnchor(bot, movementOverridden);
        return false;
    }

    // The run asks its *party hold* before it walks. A
    // real player who cannot follow stops the march where it stands -
    // the walk is as much an advance as the pull is, and "not move
    // anymore until the player comes closer" is about exactly this -
    // while a *bot* straggler has never held the walk and still does not
    // (`BotPrepOrders::PartyHolds`' own `beforeWalk` rule).
    switch (BotPrepOrders::PartyHolds(controller, bot, run, now, /*beforeWalk=*/true, movementOverridden))
    {
        case BotPrepOrders::Decision::Advance:
            break;
        case BotPrepOrders::Decision::Hold:
            BotInstanceLog::Because("party");
            return false;
        case BotPrepOrders::Decision::Left:
            return true;
    }

    // A guided walk clears its way. While the step's
    // point is still ahead, what stands on the way - a fightable hostile
    // within `Bot.Dungeon.WalkClearRange` of the puller and in its line
    // of sight, i.e. what aggros on a party walking past it - heads the
    // pull (its pack is the whole linked group around that head, whatever
    // the range or sight) and is pulled first, through the same pull path as any other pack (the gather
    // hold, the pull row, `OpenOn`). Candidates the density gate refused
    // all of hold the walk where it stands instead of marching the party
    // on into them; with nothing on the way the walk goes on as before.
    // A dungeon gate (`BotGateOrders`) holds the step that kills its boss: the walk and the walk
    // clear aim at the gate's next spawn, and the member nearest it uses it.
    // A boon (`bot_dungeon_boon`) of the step the controller decided the party uses first: the walk aims at its
    // spawn and the controller's boon order has a member able to use it use it.
    BotGateOrders::Target gate;
    BotDungeonBoonTarget boon;
    bool const boonActive = BotBoonOrders::BoonOf(bot, run, *step, now, boon);

    // A run with a pull route pulls the route's next pack, in route order, before the walk goes on: the walk
    // reaches the route's packs, and the walk clear below takes only route creatures. A density refusal holds the
    // walk as the walk clear's does. A boon the party needs is used first (the walk clear still takes what stands
    // on its way). The route's packs before a gate's boss come before the gate: the gate chooses its first spawn
    // and starts its clocks from where the route's last pack left the party, and a route pull is the step's
    // progress while the gate waits.
    if (!boonActive && !BotCrossOrders::IsCrossing(bot))
    {
        if (BotPullerRules::OverlapWaits(run.Pull.OverlapPull, bot->GetHealthPct(), BOT_DUNGEON_CHAIN_TANK_HP_PCT))
        {
            run.Pull.OverlapHeld = "tank_health";
            BotInstanceLog::Because("tank_health");
            return false;
        }
        // The boss is picked from the fight itself: the guide's walk to its step moves the puller only between the fight's own moves.
        if (!run.Pull.OverlapBoss.IsEmpty())
        {
            if (!PickOverlapBoss(controller, bot, run, pick))
                return false;
            return std::nullopt;
        }
        uint32 refusedRoute = 0;
        target = PickRoutePull(controller, bot, run, density, pack, refusedRoute);
        if (target)
        {
            if (BotGateOrders::Pending(controller, bot, run, *step))
            {
                run.Walk.GuideProgressMs = now;
                run.Walk.GuideStepMs = now;
            }
            AnchorForPick(bot, movementOverridden);
            picker = Picker::Route;
            return std::nullopt;
        }
        // The party walks past creatures it does not fight before the next route pull: the lane takes the walk over.
        if (BotPassageOrders::HoldsPuller(controller, bot, run, now))
        {
            BotInstanceLog::Because("passage");
            run.Walk.GuideProgressMs = now;
            if (movementOverridden || !BotPassageOrders::WalksToDue(controller, bot, run))
                HoldAnchor(bot, movementOverridden);
            return false;
        }
        // The puller left the fight for a route pull only, or for the boss of this step (`BotPrepOrders::UpdateLeftover`).
        if (BotPullerRules::RouteOnly(BotCrossOrders::IsCrossing(bot), run.Pull.OverlapPull, Run::PullState::OVERLAP_BOSS))
            return false;
        if (BotPullerRules::RefusalHoldsWalk(refusedRoute, party.EngagedHold.GaveUp))
        {
            run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            EmitPullHeld(controller, bot, run, now, density, "density", "route", 0.0f);
            return false;
        }
    }
    bool const gateActive = !boonActive && BotGateOrders::Decide(controller, bot, run, *step, now, gate);
    bool const useActive = boonActive || gateActive;
    bool const useArrived = boonActive ? boon.Arrived : gate.Arrived;
    BotGuideStep const& walkStep = BotGuideWalkOrders::SpawnAnchoredStep(bot, run, *step);
    if (walkClearRange > 0.0f && !BotCrossOrders::IsCrossing(bot) && (useActive ? !useArrived : BotGuideWalkOrders::GuideStepAhead(bot, run, walkStep)))
    {
        uint32 refusedOnTheWay = 0;
        target = PickNextPack(controller, bot, run, density, pack, walkClearRange, /*onTheWay=*/true, &refusedOnTheWay);

        if (target)
        {
            // The walk's point move is still in flight from earlier
            // ticks: stop it here, so the gather hold below waits with
            // the puller standing in front of the pack, not walking in.
            AnchorForPick(bot, movementOverridden);
            picker = Picker::WalkClear;
            return std::nullopt;
        }

        // A navigation-link hop took the tick.
        if (BotCrossOrders::IsCrossing(bot))
            return false;

        // Only a refusal that ends by itself holds the walk (the puller's
        // health, the creatures already fighting the party), and while
        // it holds the party is fighting or healing, not stuck: the
        // walk's progress clock is kept, as it is for a pack in hand. A
        // crowded cluster (`max_nearby`) stays crowded, so it is not
        // counted and the walk goes on as it did before the walk clear.
        // Once the engaged hold's bound is spent (creatures
        // fighting the party that nobody can reach), the walk goes on.
        if (BotPullerRules::RefusalHoldsWalk(refusedOnTheWay, party.EngagedHold.GaveUp))
        {
            run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            EmitPullHeld(controller, bot, run, now, density, "density", "walk_clear", walkClearRange);
            return false;
        }
    }

    // On a shelter in the calm the tank starts the walk only when the next shelter along the path is reached
    // before the hazard; until then it holds where it stands.
    if (BotShelterOrders::LeaveHolds(bot, now, nullptr))
    {
        BotInstanceLog::Because("shelter_wait");
        run.Walk.GuideProgressMs = now;
        if (!WalksToShelter(bot, movementOverridden))
            HoldAnchor(bot, movementOverridden);
        return false;
    }

    // The step's encounter boss waits for its room before the walk reaches it: the walk's point can stand
    // inside the boss's reach, so the room's trash is pulled from where the walk is once the boss is near. The
    // step's own `path` waypoints are walked first: each leads the walk clear to a pack of its own, and the room
    // is the last leg's.
    if (!useActive && !BotCrossOrders::IsCrossing(bot) && &BotGuideWalkOrders::GuideWalkTarget(run, walkStep) == &walkStep)
    {
        bool refused = false;
        Creature* const trash = PickBossRoomTrashAhead(controller, bot, run, walkStep, density, pack, refused);
        if (trash)
        {
            AnchorForPick(bot, movementOverridden);
            target = trash;
            picker = Picker::BossRoom;
            return std::nullopt;
        }
        if (BotCrossOrders::IsCrossing(bot))
            return false;
        if (refused && BossRoomHolds(controller, bot, run, now, movementOverridden, density))
            return false;
    }

    if (boonActive ? BotBoonOrders::BoonWalk(bot, run, boon, now, movementOverridden)
        : gateActive ? BotGateOrders::CarryOut(controller, bot, run, gate, now, movementOverridden)
        : BotGuideWalkOrders::WalkToGuideStep(bot, run, walkStep, now, movementOverridden))
        return false;

    bool bossRoom = false;
    bool bossRoomHold = false;
    target = PickGuideTarget(controller, bot, run, walkStep, density, pack, &bossRoom, &bossRoomHold);
    // The carry lane holds a boss whose carried pulls still live (`BotCarryOrders`): their gather pulls it.
    if (target && BotCarryOrders::HoldsBoss(run, target))
    {
        HoldAnchor(bot, movementOverridden);
        return false;
    }
    // The boss's room holds a pack the density gate refused: the boss waits with it, bounded.
    if (target && bossRoomHold && BossRoomHolds(controller, bot, run, now, movementOverridden, density))
        return false;
    if (target)
        picker = bossRoom ? Picker::BossRoom : Picker::Guide;
    // A navigation-link hop toward a guide head took the tick.
    else if (BotCrossOrders::IsCrossing(bot))
        return false;

    return std::nullopt;
}

bool BotPullerOrders::PullerCommit(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    Party& party = PartyOf(controller, run);
    std::vector<ObjectGuid>& pack = pick.Pack;
    Creature*& target = pick.Target;
    BotPullerRules::Picker& picker = pick.Picker;
    PullDensity const& density = pick.Density;

    // A pull that comes to where the party stands and a boss begin with the healer there and its mana back. A draw waits at its own place
    // (`BotPullApproachOrders::Execute`).
    if (target && BotPullerRules::OpensFight(picker) && !run.Pull.OverlapPull)
    {
        Creature const* const head = target->ToCreature();
        bool const boss = head && IsEncounterBoss(head) && !head->IsInCombat();
        if ((boss || party.RangedPullTarget == target->GetGUID())
            && BotPrepOrders::RestHolds(controller, bot, run, boss ? BotPrepOrders::RestAt::Boss : BotPrepOrders::RestAt::Place, now))
        {
            HoldAnchor(bot, movementOverridden);
            return false;
        }
    }

    // The run's *party hold*, in one place: the pull
    // waits for the party. A person in it is waited for on her own terms - closer
    // (she has to be able to follow), called back in party chat, and waited out
    // for minutes before the run gives up - and a bot straggler on the gather
    // terms it has always had: 30 yd and 45 s, after which the pull opens without
    // it and the assist re-acquires whoever catches up. Both live in
    // `BotPrepOrders::PartyHolds`, asked here at the gather check's place.
    switch (BotPrepOrders::PartyHolds(controller, bot, run, now, /*beforeWalk=*/false, movementOverridden,
        /*engaged=*/!BotPullerRules::OpensFight(picker), target))
    {
        case BotPrepOrders::Decision::Advance:
            break;
        case BotPrepOrders::Decision::Hold:
            BotInstanceLog::Because("party");
            return false;
        case BotPrepOrders::Decision::Left:
            return true;
    }

    if (!target)
        return false;

    BotPrepOrders::EndWaitRow(controller, run);
    party.NoPackLogMs = 0;
    party.BossRoomHold = {};

    // On a shelter in the calm the tank opens a pack only when the walk to it and on to the shelter nearest it ends before
    // the hazard.
    if (BotPullerRules::OpensFight(picker) && BotShelterOrders::LeaveHolds(bot, now, target))
    {
        BotInstanceLog::Because("shelter_wait");
        if (run.Guided)
            run.Walk.GuideProgressMs = now;
        if (!WalksToShelter(bot, movementOverridden))
            HoldAnchor(bot, movementOverridden);
        return false;
    }

    // The way to the pull crosses a patrol's walk: it passes first.
    if (BotPullerRules::OpensFight(picker) && !run.Pull.OverlapPull
        && BotPatrolOrders::WalkHolds(controller, bot, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull"))
    {
        BotInstanceLog::Because("patrol");
        run.Walk.GuideProgressMs = now;
        HoldAnchor(bot, movementOverridden);
        return false;
    }

    // A patrol or wanderer whose path or wander area reaches the planned fight is pulled alone first when it
    // stands clear of everything else, or the pull waits for it to walk away. A fight already under way is not held, and
    // neither is a pull brought to one: `BotPrepOrders::NextBeside` asked the way to it, and its projection counts the patrols that join.
    if (BotPullerRules::OpensFight(picker) && !run.Pull.OverlapPull)
    {
        if (!PatrolGate(controller, bot, run, density, target, pack, BotPullerRules::PickerName(picker), now))
        {
            BotInstanceLog::Because("patrol");
            if (run.Guided)
                run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            return false;
        }
    }
    party.PatrolWaitRoamer = ObjectGuid::Empty;
    party.PatrolWaitSinceMs = 0;
    party.PatrolWaitEvalMs = 0;
    party.PatrolWaitTotalSinceMs = 0;
    party.PatrolWaitDone.clear();
    party.PatrolInPack.clear();

    // The door of a boss's room shuts as the fight begins: nobody is left outside it, or on the way out after the last creature.
    if (BotPullerRules::OpensFight(picker))
        if (Creature* const boss = target->ToCreature(); boss && IsEncounterBoss(boss) && !boss->IsInCombat()
            && !BotBossFloorOrders::DoorParts(boss, bot) && BotBossFloorOrders::AskDoor(bot, run, boss, now) == BotBossFloorRules::Answer::Waits)
        {
            BotInstanceLog::Because("boss_door_member");
            if (run.Guided)
                run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            return false;
        }

    // A boss pull opens after the pre-pull phase: the countdown, the members' openers timed to land at the pull.
    if (BotPullerRules::OpensFight(picker))
        if (Creature* const boss = target->ToCreature(); boss && IsEncounterBoss(boss) && !boss->IsInCombat()
            && BotPrepOrders::CommitHolds(controller, bot, run, boss, now, movementOverridden))
        {
            if (run.Guided)
                run.Walk.GuideProgressMs = now;
            return false;
        }

    // The pack the pull commits to holds only the creatures the puller can reach - the head's own reach
    // test, once per commit, on every other member (the creatures already fighting the party are kept: they are in
    // the fight whatever the pull does). The re-open (`NearestAlivePackMember`) never opens on one left out.
    DropUnreachableMembers(controller, bot, run, target, pack, density.EngagedGuids);

    // The controller plans how the puller reaches the pull (`BotPullApproachOrders`): the walk round what the pull does
    // not take, and a chained pull's gather (never while the party fights already). Not on an engaged pick nor a
    // ranged pull.
    bool const walkPlan = BotPullerRules::OpensFight(picker) && party.RangedPullTarget != target->GetGUID()
        && !run.Chain.ChainGathering;
    if (walkPlan)
    {
        bool fighting = false;
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMapId() == run.MapId
                    && member->IsAlive() && BotPrepOrders::FightsBesidesLeftover(run, member))
                    fighting = true;
        BotPullApproachOrders::Ask(run, target, !fighting, now);
    }

    ++run.Pulls;
    run.Pack = std::move(pack);
    run.PackAlive.clear();
    run.Pull.PackHealth.clear();
    for (ObjectGuid const& guid : run.Pack)
    {
        run.PackAlive[guid] = true;
        Creature const* const seeded = ObjectAccessor::GetCreature(*bot, guid);
        run.Pull.PackHealth[guid] = seeded && seeded->IsAlive() ? seeded->GetHealth() : 0;
    }
    run.Pull.PackClearedLogged = false;
    run.Pull.PackClearedMs = 0;
    run.Pull.PackStartedMs = now;
    run.Pull.PackIdleMs = 0;
    run.Pull.PackLastTickMs = now;
    run.Pull.PackEngaged = false;
    run.Pull.PackWalkClear = BotPullerRules::SkippedWhenGivenUp(picker);
    if (picker == Picker::Guide)
        party.PackLinked = party.PackLinkedPuller = uint32(run.Pack.size());

    // The gather state at the moment the pull opens, and the committed pack by spawn id.
    float gatherWorstYd = 0.0f;
    std::string gatherWorstName;
    bool gatherAllSight = true;
    uint32 gatherLiving = 0;
    BotPrepOrders::MeasureGather(bot, run, gatherWorstYd, gatherWorstName, gatherAllSight, gatherLiving);
    std::string packSpawns;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
            packSpawns += Trinity::StringFormat("{}{}", packSpawns.empty() ? "" : ",", member->GetSpawnId());

    std::string healerManaName;
    float const healerMana = BotPrepOrders::HealerManaFloor(bot, run, healerManaName);
    // How the healers' hold gated this pull: `in_combat` (a member was fighting when it was picked: the fight is
    // already on and no hold applies), `gave_up` (the hold ran out for this pull), else `ready`; and the healers
    // below their `ready` line as it opens.
    bool partyInCombat = false;
    uint32 healersNotReady = 0;
    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
                continue;
            partyInCombat = partyInCombat || member->IsInCombat();
            if (!IsRealPlayer(member) && sBotRotationMgr->IsPartyHealer(member) && !sBotRotationMgr->IsReadyForCombat(member))
                ++healersNotReady;
        }
    char const* const healerGate = partyInCombat ? "in_combat" : BotPrepOrders::HealersGaveUp(controller, run) ? "gave_up" : "ready";
    // The boss pull after a countdown was announced when the countdown began.
    if (!BotPrepOrders::PrePullDone(controller, run, target->GetGUID()))
        Announce(run, "Pull", bot->GetName() + " pulls the next pack", 2);
    RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "pulling").Str("picker", BotPullerRules::PickerName(picker)).UInt("entry", target->GetEntry())
        .Str("name", target->GetName()).UInt("pack", run.Pack.size()).UInt("linked", party.PackLinked)
        .UInt("linked_puller_pool", party.PackLinkedPuller).UInt("pull_n", run.Pulls)
        .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY())
        .Real("target_yd", bot->GetDistance(target)).Real("tank_hp_pct", bot->GetHealthPct())
        .Real("gather_worst_yd", gatherWorstYd).Str("gather_worst", gatherWorstName).Bool("gather_all_sight", gatherAllSight)
        .UInt("gather_living", gatherLiving).Real("gather_radius", std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius))
        .Bool("gather_timed_out", BotPrepOrders::PullGatherTimedOut(controller, run)).Str("pack_spawns", packSpawns)
        .Real("healer_mana_min", healerMana).Str("healer_mana_min_name", healerManaName)
        .Str("healer_gate", healerGate).UInt("healers_not_ready", healersNotReady)
        .Json("refused", PullRefusalJson(party.PullRefused)).Emit();
    party.PullRefused.clear();

    CloseOrder(controller, run.Group, OrderState::Cancelled, Reason::OtherOrder, now);
    Order order;
    order.Kind = OrderKind::Pull;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = run.Group;
    order.Target = target->GetGUID();
    order.TargetEntry = target->GetEntry();
    order.Pull.Picker = BotPullerRules::PickerName(picker);
    order.Pull.PullN = run.Pulls;
    order.Pull.Pack = uint32(run.Pack.size());
    order.Pull.RoutePull = picker == Picker::Route ? run.PullRoute.LastPull : 0;
    BotOrder::Board& board = controller.OrderBoard();
    Order& issued = board.Issue(std::move(order), now);
    board.SetState(issued, OrderState::Accepted, Reason::None, now);

    run.Pull.AddsSeen.clear();
    run.Pull.DeathsBefore = run.Deaths;
    BotTankOrders::PickHoldSpot(bot, run, target);

    // A ranged pull: the tank's taunt brings the creature to where the party stands, and the tank does not walk to it.
    run.Pull.PackRanged = party.RangedPullTarget == target->GetGUID();
    party.RangedPullTarget = ObjectGuid::Empty;
    if (run.Pull.PackRanged)
    {
        run.Pull.PackWalkClear = true;
        party.RangedPullDone.insert(target->GetGUID());
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        if (party.RangedPullPointTarget == target->GetGUID())
        {
            party.RangedPullPointTarget = ObjectGuid::Empty;
            party.RangedPullWalking = true;
            TC_LOG_INFO("bots", "Bot '{}' ranged pull: {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) out of sight, walking to the sight point ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd away",
                bot->GetName(), target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
                target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), party.RangedPullX, party.RangedPullY, party.RangedPullZ,
                bot->GetExactDist(party.RangedPullX, party.RangedPullY, party.RangedPullZ));
            RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "walking")
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).Real("target_yd", bot->GetExactDist(target))
                .Real("x", party.RangedPullX).Real("y", party.RangedPullY).Real("z", party.RangedPullZ)
                .Real("point_yd", bot->GetExactDist(party.RangedPullX, party.RangedPullY, party.RangedPullZ)).Emit();
            RangedPullWalkStep(controller, bot, run);
            return false;
        }
        party.RangedPullWalking = false;
        if (!RangedPullTaunt(bot, run, target))
            RangedPullGiveUp(bot, run, target, "taunt_failed");
        return false;
    }

    // The walk plan's first leg opens the pull once the controller has planned it.
    if (walkPlan)
        return false;

    OpenOn(bot, target, movementOverridden);
    return false;
}

void BotPullerOrders::UpdateCommitted(BotInstanceController& controller, Player* bot, Run& run, uint32 now)
{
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
        [&run](std::pair<ObjectGuid const, bool> const& entry) { return entry.second && !run.Pull.Leftover.count(entry.first); });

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
    uint32 const lootMs = BotPrepOrders::LootStandMs(run, bot);
    if (now - run.Pull.PackClearedMs < lootMs)
        return;

    // The pack is looted (or the window is over): the next tick picks the next
    // one, so the party keeps moving deeper into the instance.
    LetGo(controller, run, OrderState::Landed, Reason::None, now);
}

BotPullerOrders::Party& BotPullerOrders::PartyOf(BotInstanceController& controller, Run const& run)
{
    return controller.PullerState().Parties[run.Group];
}

void BotPullerOrders::LetGo(BotInstanceController& controller, Run& run, OrderState state, Reason why, uint32 now)
{
    run.Pack.clear();
    run.PackAlive.clear();
    run.Pull.PackHealth.clear();
    run.Pull.PackClearedLogged = false;
    run.Pull.PackClearedMs = 0;
    run.Pull.PackStartedMs = 0;
    run.Pull.PackIdleMs = 0;
    run.Pull.PackLastTickMs = 0;
    run.Pull.PackEngaged = false;
    run.Pull.PackWalkClear = false;
    run.Pull.PackRanged = false;
    PartyOf(controller, run).RangedPullWalking = false;
    CloseOrder(controller, run.Group, state, why, now);
}

void BotPullerOrders::CloseOrder(BotInstanceController& controller, ObjectGuid party, OrderState state, Reason why, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Pull))
        if (order.Party == party && BotOrder::IsOpen(order.State))
            board.SetState(order, state, why, now);
}

bool BotPullerOrders::Opens(Player const* puller, Run const& run)
{
    Unit const* const victim = puller->GetVictim();
    Creature const* const creature = victim ? victim->ToCreature() : nullptr;
    return creature && creature->IsAlive() && !BotWakeGate::AnswersFight(creature)
        && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
}

void BotPullerOrders::DropOpening(Player* puller, Run const& run)
{
    if (!Opens(puller, run))
        return;
    puller->AttackStop();
    if (puller->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE && BotAI::MayMoveBot(puller, MoveOwner::Run, "drop_opening"))
    {
        puller->GetMotionMaster()->MoveIdle();
        puller->StopMoving();
    }
}

void BotPullerOrders::EndFlagged(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now)
{
    Party& party = PartyOf(controller, run);
    if (party.FlaggedLookMs && getMSTimeDiff(party.FlaggedLookMs, now) < FLAGGED_LOOK_MS)
        return;
    party.FlaggedLookMs = now ? now : 1;
    Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
    // A creature of an encounter in progress is its script's.
    if (InstanceScript const* const script = map->GetInstanceScript(); !group || (script && script->IsEncounterInProgress()))
    {
        party.FlaggedMs.clear();
        return;
    }

    std::map<Creature*, std::vector<Player*>> flagged;
    std::set<Unit const*> victims;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMap() != map)
            continue;
        victims.insert(member->GetVictim());
        if (Pet const* const pet = member->GetPet())
            victims.insert(pet->GetVictim());
        if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
            continue;
        for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
            if (Creature* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                && !creature->IsControlledByPlayer() && !BotWakeGate::AnswersFight(creature))
                flagged[creature].push_back(member);
    }

    std::map<ObjectGuid, uint32> since;
    for (auto const& [creature, members] : flagged)
    {
        if (victims.count(creature))
            continue;
        auto const known = party.FlaggedMs.find(creature->GetGUID());
        uint32 const sinceMs = known == party.FlaggedMs.end() ? party.FlaggedLookMs : known->second;
        if (!BotAssistRules::EndsFlagged(false, false, getMSTimeDiff(sinceMs, now)))
        {
            since.emplace(creature->GetGUID(), sinceMs);
            continue;
        }
        RunRow("pull", "flag_ended", members.front(), run.Group, run.InstanceId).UInt("pull_n", run.Pulls).UInt("entry", creature->GetEntry())
            .Str("name", creature->GetName()).UInt("spawn_id", uint32(creature->GetSpawnId())).Str("guid", creature->GetGUID().ToString())
            .UInt("members", uint32(members.size())).Real("member_yd", members.front()->GetExactDist(creature))
            .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
            .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
        for (Player* const member : members)
        {
            auto const& references = member->GetCombatManager().GetPvECombatRefs();
            if (auto const itr = references.find(creature->GetGUID()); itr != references.end())
                itr->second->EndCombat();
        }
    }
    party.FlaggedMs = std::move(since);
}

void BotPullerOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    if (map)
        for (ObjectGuid const& groupGuid : controller.RunGroups())
            if (Run* const run = controller.FindRun(groupGuid))
                EndFlagged(controller, map, *run, now);
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Pull))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        // Another lane may let the committed pack go (a wipe's resume, a staged start).
        Run const* const run = controller.FindRun(order.Party);
        if (!run || run->Pack.empty())
            board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
    }
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Pull && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
    BotOrder::EmitChanges(board, map);
}

void BotPullerOrders::NoteResume(BotInstanceController& controller, Run const& run)
{
    Party& party = PartyOf(controller, run);
    Party fresh;
    fresh.PullSkip = std::move(party.PullSkip);
    fresh.SkipOrder = party.SkipOrder;
    fresh.BossRoomUnreachable = std::move(party.BossRoomUnreachable);
    fresh.BossPullTrashOrder = party.BossPullTrashOrder;
    party = std::move(fresh);
}

bool BotPullerOrders::PassesOver(Player* bot, ObjectGuid creature)
{
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;
    Party const& party = PartyOf(*entry.Controller(), *entry);
    return party.PullSkip.count(creature) || party.RangedPullDone.count(creature);
}

void BotPullerOrders::UpdatePack(Player* bot, Run& run, uint32 now)
{
    // The run's kill book always runs, pack or no pack: a
    // run with no committed pack is still in a fight - the assist's own, the fight
    // an event started, the boss that walked into the party - and those kills
    // belong in the book exactly the same. Crediting from the book rather than
    // from `run.Pack` counts a boss the assist picked up.
    BotCompletionOrders::ScanKillBook(bot, run, now);
    // The book is the run's: every member ticks it, and the members of one instance tick in turn inside the same
    // map update, so it is credited once per world tick (the game time stamps the tick).
    if (uint32 const tickMs = GameTime::GetGameTimeMS(); run.KillBook.BookCreditTickMs != tickMs || !tickMs)
    {
        run.KillBook.BookCreditTickMs = tickMs;
        BotPerf::Scope const creditScope(BotPerf::Id::DungeonCreditKillBook);
        BotCompletionOrders::CreditKillBook(bot, run);
    }
    BotCompletionOrders::LootKillBook(bot, run, now);
}

bool BotPullerOrders::SetGatherMax(ObjectGuid group, uint32 maxCreatures)
{
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock const controllerLock(*controller);
        if (!controllerLock.Owns())
            continue;
        if (auto const it = controller->Runs.find(group); it != controller->Runs.end())
        {
            it->second->GatherMax = maxCreatures;
            return true;
        }
    }
    return false;
}

bool BotPullerOrders::SetCarry(ObjectGuid group, bool allowed)
{
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock const controllerLock(*controller);
        if (!controllerLock.Owns())
            continue;
        if (auto const it = controller->Runs.find(group); it != controller->Runs.end())
        {
            it->second->CarryAllowed = allowed;
            it->second->Carry = {};
            // No difficulty read yet: the next `RunRoute` loads the route again.
            it->second->PullRoute.Difficulty = 0;
            return true;
        }
    }
    return false;
}

bool BotPullerOrders::PartyFightingPack(Player* bot, Run& run)
{
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        for (ObjectGuid const& guid : run.Pack)
        {
            if (member->GetVictim() && member->GetVictim()->GetGUID() == guid)
                return true;
            if (member->getAttackers().count(ObjectAccessor::GetCreature(*member, guid)))
                return true;
        }
    }

    return false;
}

Creature* BotPullerOrders::NearestAlivePackMember(Player* bot, Run& run)
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;

    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!IsFightableHostile(bot, creature))
            continue;
        // A member the puller dropped as unreachable and never engaged is not re-opened on.
        if (BotAI::HoldsUnreachable(bot, guid))
            continue;

        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }

    return best;
}

void BotPullerOrders::NoteAdds(Player* bot, Run& run, PullDensity const& live)
{
    if (run.Pack.empty())
        return;

    float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);
    for (ObjectGuid const& guid : live.EngagedGuids)
    {
        if (std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end() || !run.Pull.AddsSeen.insert(guid).second)
            continue;

        Creature* const add = ObjectAccessor::GetCreature(*bot, guid);
        if (!add)
            continue;

        // How it may have come: an assist call or a formation of a pack member (the core brings those in), else
        // proximity (it saw a member).
        char const* link = "none";
        float packYd = std::numeric_limits<float>::max();
        for (ObjectGuid const& memberGuid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, memberGuid))
            {
                packYd = std::min(packYd, member->GetExactDist2d(add));
                if (member->GetFormation() && member->GetFormation() == add->GetFormation())
                    link = "formation";
                else if (std::string_view(link) == "none" && assist > 0.0f && member->GetFaction() == add->GetFaction()
                    && member->IsWithinDist(add, assist, true, false, false))
                    link = "assist";
            }

        float nearestMemberYd = bot->GetExactDist2d(add);
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMapId() == run.MapId && member->IsAlive())
                        nearestMemberYd = std::min(nearestMemberYd, member->GetExactDist2d(add));

        RunRow("pull", "add", bot, run.Group, run.InstanceId).UInt("pull_n", run.Pulls).UInt("entry", add->GetEntry())
            .Str("name", add->GetName()).UInt("spawn_id", uint32(add->GetSpawnId())).Str("link", link)
            .Real("tank_yd", bot->GetExactDist2d(add)).Real("nearest_member_yd", nearestMemberYd)
            .Real("pack_yd", packYd == std::numeric_limits<float>::max() ? -1.0f : packYd)
            .Real("x", add->GetPositionX()).Real("y", add->GetPositionY())
            .Str("victim", add->GetVictim() ? add->GetVictim()->GetName() : std::string()).Emit();
    }
}

void BotPullerOrders::HoldAnchor(Player* bot, bool movementOverridden)
{
    if (movementOverridden || bot->GetVictim())
        return;

    // A patrol that comes to the place it waits at finds the party there: it waits beside the walk.
    if (BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID()); entry && entry->Tank == bot->GetGUID() && entry->MapId == bot->GetMapId())
        if (BotInstanceController* const controller = entry.Controller(); controller && BotPatrolOrders::HoldsAside(*controller, bot, *entry, getMSTime()))
            return;

    // An anchor walking through a hazard liquid keeps walking to its spline's end: stopped in the liquid it would step
    // back out to the bank it came from (BotAI::UpdateLiquidHazard), and the walk would lead it in again. It holds on
    // the dry ground at the end; a spline that ends in the liquid is the step-out's.
    BotHazard::LiquidContact contact;
    if (!bot->movespline->Finalized() && BotHazard::InHarmfulLiquid(bot, contact))
        return;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
}

void BotPullerOrders::Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest)
{
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForGroup(run.Group))
        controller->NoteAnnouncement(run.Group, label, std::move(text), priority, latest);
}

Creature* BotPullerOrders::FollowNextTarget(Player* member)
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return nullptr;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return nullptr;
    if (!entry || entry->MapId != member->GetMapId() || entry->Pack.empty())
        return nullptr;
    Creature* const head = ObjectAccessor::GetCreature(*member, entry->Pack.front());
    return head && head->IsAlive() && !head->IsInCombat() ? head : nullptr;
}

void BotPullerOrders::OpenOn(Player* bot, Unit* target, bool movementOverridden)
{
    if (!target || !target->IsAlive())
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` refuses:
    // "player cannot attack in mount state"), and the travel layer keeps a bot
    // mounted out of combat - the same dismount the assist makes.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    if (bot->GetVictim() != target && !bot->Attack(target, !BotAI::StealthHoldsMelee(bot, target)))
        return;

    // As in the assist: `Attack` alone does not put the attacker *in combat*
    // with its victim, and the rotation's steps are gated on combat - a
    // puller that only auto-attacked would close in silently and cast
    // nothing on the way. Only within the pull range: a pack re-opened from
    // the entrance after a wipe would otherwise be pulled from across the
    // instance, and a boss puts the whole party in its fight at once. Beside the last creatures of a fight the puller is in
    // combat already: a reference to a creature it has not reached would count as that creature's fight, and the puller stay where it is.
    float const pullRange = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    if (!(bot->IsInCombat() && BotPullChainOrders::LeftoverRuns(bot)) && !bot->IsInCombatWith(target)
        && bot->IsWithinDistInMap(target, pullRange))
        bot->SetInCombatWith(target);

    BotAI::FaceForAction(bot, target);

    if (movementOverridden || bot->IsWithinMeleeRange(target))
        return;

    // Walk it in. `UpdateCombatPosture` takes this over the tick the assist
    // holds the target (which is the moment the pack starts hitting back or a
    // member joins); this is the approach before that, so the puller is never
    // left standing at range with a victim.
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing
        ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;

    // Once the pack is fighting, the tank holds the fight at its hold spot instead of chasing into the
    // room.
    if (BotTankOrders::TankHoldsSpot(bot, target))
        return;

    // The approach spends a ready gap closer or leap (Wild Charge, Charge, Infernal Strike) on the way in.
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && BotAI::UsePullWalkAbility(bot, target))
        return;

    if (chase && chase->GetTarget() == target)
        return;

    // The stand lane's step runs to its end.
    if (BotPullApproachOrders::StandStepping(bot))
        return;

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && !BotSteer::SteerBeyondHorizon(bot, target, "dungeon_chase"))
        motion->MoveChase(target);
}
