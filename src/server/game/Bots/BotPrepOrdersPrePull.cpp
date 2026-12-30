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

#include "BotGuideWalkOrders.h"
#include "BotPrepOrders.h"
#include "BotAI.h"
#include "BotEncounterBoss.h"
#include "BotFinishRules.h"
#include "BotCarryOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotPrePull.h"
#include "BotPullerOrders.h"
#include "BotWakeGate.h"
#include "InstanceBotInfo.h"

// The pre-pull phase of the preparation lane: the countdown before a boss pull and the members' spots during it.

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderState;
    using BotOrder::PrepStep;
    using BotOrder::Reason;

    /// How far past a boss's aggro radius the puller starts the pre-pull phase of a boss the guide walks into.
    constexpr float PREPULL_REACH_YD = 15.0f;
    /// The pre-pull spots of a boss the guide walks into: the height a spot may differ from the puller's hold, and the
    /// arrival test.
    constexpr float PREPULL_SPOT_DZ = 3.0f;
    constexpr float PREPULL_SPOT_ARRIVED_YD = 1.0f;
    /// The openers' casts end this long after the countdown, so the puller's opening comes first.
    constexpr uint32 PREPULL_LAND_SLACK_MS = 800;

    constexpr char const* HOLD_SETTLE = "settle";
    constexpr char const* HOLD_COUNTDOWN = "countdown";

    /// Milliseconds until the instance makes \a boss attackable; 0 when it is or the moment is not known.
    uint32 AttackableInMs(Creature* boss)
    {
        return InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss);
    }
}

bool BotPrepOrders::WalkInHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (!run.Guided || !run.Guide)
        return false;
    BotGuideStep const* const killStep = BotGuideWalkOrders::CurrentGuideStep(run);
    if (!killStep || killStep->Action != BotGuideAction::Kill)
        return false;

    PrePullState& prePull = PartyOf(controller, run).PrePull;
    for (uint32 const entry : killStep->NpcEntries())
    {
        Creature* const boss = bot->FindNearestCreature(entry, PREPULL_REACH_YD + 30.0f);
        if (!boss || !IsEncounterBoss(boss) || boss->IsInCombat() || prePull.Done == boss->GetGUID()
            || bot->GetExactDist2d(boss) > AggroRadius(boss, bot) + PREPULL_REACH_YD
            || BotCarryOrders::HoldsBoss(run, boss))
            continue;
        // An immune boss the instance names no attackable moment for waits for its gate: the party goes on with the gate's uses.
        if (boss->IsImmuneToPC() && !AttackableInMs(boss))
            continue;
        if (prePull.Boss != boss->GetGUID() || !prePull.EndMs)
        {
            prePull.WalkIn = killStep->HasWorldCoordinate;
            prePull.CentreX = killStep->HasWorldCoordinate ? killStep->WorldX : boss->GetPositionX();
            prePull.CentreY = killStep->HasWorldCoordinate ? killStep->WorldY : boss->GetPositionY();
            prePull.HoldX = bot->GetPositionX();
            prePull.HoldY = bot->GetPositionY();
            prePull.HoldZ = bot->GetPositionZ();
        }
        if (!(prePull.Boss == boss->GetGUID() && prePull.EndMs) && RestHolds(controller, bot, run, RestAt::Boss, now))
        {
            BotPullerOrders::HoldAnchor(bot, movementOverridden);
            return true;
        }
        if (PrePullHolds(controller, bot, run, boss, now, movementOverridden))
        {
            run.Walk.GuideProgressMs = now;
            return true;
        }
        if (prePull.Done == boss->GetGUID() && !run.Wipe && !boss->IsImmuneToPC())
            BotPullerOrders::OpenOn(bot, boss, movementOverridden);
        break;
    }
    return false;
}

bool BotPrepOrders::CommitHolds(BotInstanceController& controller, Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden)
{
    PrePullState& prePull = PartyOf(controller, run).PrePull;
    if (prePull.Boss != boss->GetGUID() || !prePull.EndMs)
        prePull.WalkIn = false;
    return PrePullHolds(controller, bot, run, boss, now, movementOverridden);
}

bool BotPrepOrders::PrePullHolds(BotInstanceController& controller, Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden)
{
    using BotPrePull::Phase;

    PrePullState& prePull = PartyOf(controller, run).PrePull;
    if (run.Wipe || run.Ending || prePull.Done == boss->GetGUID())
        return false;
    // A boss brought to a fight is pulled at once: the party fights, no countdown runs.
    if (run.Pull.OverlapBoss == boss->GetGUID())
    {
        prePull.Done = boss->GetGUID();
        return false;
    }

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    uint32 const countdownS = BotPrePull::CountdownS(run.PullRoute.KeyLevel);
    uint32 members = 0;
    Player* fighting = nullptr;
    Player const* farthest = nullptr;
    float farthestYd = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        ++members;
        if (float const yd = member->GetExactDist2d(bot); yd > farthestYd)
        {
            farthest = member;
            farthestYd = yd;
        }
        if (!member->IsInCombat())
            continue;
        fighting = member;
        break;
    }

    // A boss the instance makes attackable at a known moment: the countdown ends with it.
    bool const waitsForBoss = !fighting && BotPrePull::AwaitsBoss(prePull.Boss == boss->GetGUID() && prePull.EndMs, AttackableInMs(boss), countdownS);
    if (waitsForBoss)
    {
        GiveHold(controller, bot, run, HOLD_SETTLE, now);
        BotGuideWalkOrders::KeepGuideClocks(run, now);
        BotPullerOrders::HoldAnchor(bot, movementOverridden);
        return true;
    }

    // A member still on its way to the party (an errand to a boon) is waited for before the countdown, bounded.
    if (!fighting && !boss->IsInCombat())
    {
        // With the party together the wait is over; a later pull of the boss may wait again.
        if (farthestYd <= BotPrePull::AWAY_YD)
            prePull.AwayBoss.Clear();
        bool const waiting = prePull.AwayBoss == boss->GetGUID();
        if (waiting && BotPrePull::ComesCloser(farthestYd, prePull.AwayNearestYd))
        {
            prePull.AwayMs = now ? now : 1;
            prePull.AwayNearestYd = farthestYd;
        }
        if (BotPrePull::AwaitsMember(prePull.Boss == boss->GetGUID() && prePull.EndMs, farthestYd, waiting ? getMSTimeDiff(prePull.AwayMs, now) : 0))
        {
            if (!waiting)
            {
                prePull.AwayBoss = boss->GetGUID();
                prePull.AwayMs = now ? now : 1;
                prePull.AwayNearestYd = farthestYd;
                RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "waits_for_member").UInt("entry", boss->GetEntry())
                    .Str("name", boss->GetName()).Str("member", farthest->GetName()).Real("yd", farthestYd).Emit();
            }
            GiveHold(controller, bot, run, HOLD_SETTLE, now);
            BotGuideWalkOrders::KeepGuideClocks(run, now);
            BotPullerOrders::HoldAnchor(bot, movementOverridden);
            return true;
        }
    }

    // Before the countdown, a member still in combat from the last pack (its combat outlasts the pack by a few seconds)
    // is waited for at the hold, bounded: the walk on would carry the puller into the boss's radius.
    bool const counting = prePull.Boss == boss->GetGUID() && prePull.EndMs;
    if (fighting && !counting && !boss->IsInCombat() && prePull.SettleBoss != boss->GetGUID())
    {
        prePull.SettleBoss = boss->GetGUID();
        prePull.SettleMs = now ? now : 1;
        RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "settling")
            .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", fighting->GetName()).Emit();
    }

    // The last creatures of the fight before are ended first (`BotFinish::BossWaits`).
    uint32 carried = 0, others = 0;
    if (fighting)
        for (auto const& [guid, combat] : fighting->GetCombatManager().GetPvECombatRefs())
            if (Creature const* const creature = combat->GetOther(fighting)->ToCreature(); creature && creature->IsAlive())
            {
                if (BotCarryOrders::IntoOf(run, creature) == boss->GetEntry())
                    ++carried;
                else if (run.Pull.Finish.contains(guid))
                    ++others;
            }
    uint32 const settledMs = BotFinish::SettledMs(getMSTimeDiff(prePull.SettleMs, now), BotFinish::BossWaits(carried, others));

    switch (BotPrePull::PhaseOf(fighting != nullptr, counting, boss->IsInCombat(), settledMs,
        getMSTimeDiff(prePull.StartMs, now), int32(prePull.EndMs - now)))
    {
        case Phase::Settle:
            GiveHold(controller, bot, run, HOLD_SETTLE, now);
            BotGuideWalkOrders::KeepGuideClocks(run, now);
            BotPullerOrders::HoldAnchor(bot, movementOverridden);
            return true;
        case Phase::Abort:
            // A fight on the party ends the phase: the pull goes ahead as the fight stands.
            if (counting || prePull.SettleBoss == boss->GetGUID())
                RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "aborted").Str("why", "in_combat")
                    .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", fighting->GetName())
                    .Real("seconds", getMSTimeDiff(prePull.StartMs, now) / 1000.0).Emit();
            EndHold(controller, bot, HOLD_SETTLE, true, now);
            prePull.Done = boss->GetGUID();
            prePull.Boss = ObjectGuid::Empty;
            prePull.StartMs = 0;
            prePull.EndMs = 0;
            prePull.LandMs = 0;
            return false;
        case Phase::Start:
        {
            EndHold(controller, bot, HOLD_SETTLE, false, now);
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    Close(controller.OrderBoard(), member->GetGUID(), PrepStep::Spot, OrderState::Cancelled, Reason::NeedGone, now);
            prePull.Boss = boss->GetGUID();
            prePull.StartMs = now ? now : 1;
            prePull.EndMs = prePull.StartMs + countdownS * IN_MILLISECONDS;
            // The puller's opening at the countdown's end puts the boss, and with the encounter the raid, in combat: the
            // openers land just after it.
            float const walkYd = std::max(0.0f, bot->GetExactDist2d(boss) - bot->GetMeleeRange(boss));
            prePull.LandMs = BotPrePull::LandMs(prePull.StartMs, countdownS * IN_MILLISECONDS, PREPULL_LAND_SLACK_MS);

            // The group countdown a player sees (`/countdown`): the same timer a member's own countdown starts.
            group->StartCountdown(CountdownTimerType::PlayerCountdown, Seconds(countdownS));
            WorldPackets::Misc::StartTimer timer;
            timer.Type = CountdownTimerType::PlayerCountdown;
            timer.TotalTime = Seconds(countdownS);
            timer.TimeLeft = Seconds(countdownS);
            timer.PlayerGuid = bot->GetGUID();
            group->BroadcastPacket(timer.Write(), false);

            RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "started").UInt("entry", boss->GetEntry())
                .Str("name", boss->GetName()).Str("guid", boss->GetGUID().ToString()).UInt("countdown_s", countdownS)
                .UInt("land_ms", prePull.LandMs - prePull.StartMs).Real("walk_yd", walkYd).UInt("members", members).Emit();
            BotPullerOrders::Announce(run, "Pull", Trinity::StringFormat("{} pulls {} in {}", bot->GetName(), boss->GetName(), countdownS), 2);
            TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown {} s on {} '{}' ({} members), openers land {} ms after it starts",
                bot->GetName(), countdownS, boss->GetEntry(), boss->GetName(), members, prePull.LandMs - prePull.StartMs);
            [[fallthrough]];
        }
        case Phase::Count:
            GiveHold(controller, bot, run, HOLD_COUNTDOWN, now);
            BotGuideWalkOrders::KeepGuideClocks(run, now);
            // A boss the guide walks into: the puller takes its own spot on the edge with the members.
            if (!prePull.WalkIn || movementOverridden || !PrePullOwnsMovement(bot))
                BotPullerOrders::HoldAnchor(bot, movementOverridden);
            return true;
        case Phase::Pull:
            break;
    }

    // The countdown is over: the puller opens on the boss; `LandMs` stays for the openers until the fight is on.
    RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "pull").UInt("entry", boss->GetEntry())
        .Str("name", boss->GetName()).Real("seconds", getMSTimeDiff(prePull.StartMs, now) / 1000.0)
        .Real("boss_yd", bot->GetExactDist2d(boss)).Emit();
    TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown over, pulling {} '{}'", bot->GetName(), boss->GetEntry(), boss->GetName());
    EndHold(controller, bot, HOLD_COUNTDOWN, false, now);
    prePull.Done = boss->GetGUID();
    prePull.EndMs = 0;
    return false;
}

Order& BotPrepOrders::GiveSpot(BotInstanceController& controller, Player* bot, Run const& run, Creature const* boss, uint32 now)
{
    PrePullState const& prePull = PartyOf(controller, run).PrePull;
    // The member's band: the tanks on the edge (the puller in the middle), then melee, ranged and healers a few yards further
    // back (`BotPrePull::SpotBackYd`); its place in the band is its slot among the members of its band.
    bool const puller = run.Tank == bot->GetGUID();
    char const* const role = puller ? "tank" : MemberRole(bot);
    float const backYd = BotPrePull::SpotBackYd(role);
    uint32 slot = 0;
    if (Group* const group = bot->GetGroup(); group && !puller)
    {
        if (!strcmp(role, "tank"))
            slot = 1;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member == bot)
                break;
            if (!member || member->GetGUID() == run.Tank)
                continue;
            if (!strcmp(MemberRole(member), role))
                ++slot;
        }
    }

    float const cx = prePull.CentreX;
    float const cy = prePull.CentreY;
    float const holdR = std::hypot(prePull.HoldX - cx, prePull.HoldY - cy);
    float const bearing = std::atan2(prePull.HoldY - cy, prePull.HoldX - cx);
    float const offsetYd = BotPrePull::SpotOffsetYd(slot);
    float const angle = bearing + (holdR > 1.0f ? offsetYd / holdR : 0.0f);
    Map* const map = bot->GetMap();

    // Inward from the hold's radius along the member's bearing while the spot stays clear of every un-engaged
    // creature's aggro radius and its margin (`ClearOfUnengaged`), then back by the band's yards.
    std::array<float, 3> best = { prePull.HoldX, prePull.HoldY, prePull.HoldZ };
    bool found = false;
    float edgeR = holdR;
    for (float r = holdR; r >= 2.0f; r -= 1.0f)
    {
        float const x = cx + std::cos(angle) * r;
        float const y = cy + std::sin(angle) * r;
        float const z = map->GetHeight(bot->GetPhaseShift(), x, y, prePull.HoldZ + 4.0f, true, 10.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - prePull.HoldZ) > PREPULL_SPOT_DZ)
            break;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (!BotWakeGate::ClearOfUnengaged(bot, run, x, y, z, nearest, margin))
            break;
        edgeR = r;
        found = true;
    }
    if (found)
    {
        float const r = std::min(holdR, edgeR + backYd);
        float const x = cx + std::cos(angle) * r;
        float const y = cy + std::sin(angle) * r;
        float const z = map->GetHeight(bot->GetPhaseShift(), x, y, prePull.HoldZ + 4.0f, true, 10.0f);
        if (std::isfinite(z) && z > INVALID_HEIGHT)
            best = { x, y, z };
    }
    RunRow("pull", "prepull_spot", bot, run.Group, run.InstanceId).Str("role", role).UInt("slot", slot)
        .Bool("found", found).Real("centre_yd", std::hypot(best[0] - cx, best[1] - cy)).Real("hold_centre_yd", holdR)
        .Real("boss_yd", boss->GetExactDist2d(best[0], best[1])).Real("walk_yd", bot->GetExactDist2d(best[0], best[1]))
        .Real("x", best[0]).Real("y", best[1]).Real("z", best[2]).Emit();

    Order fresh;
    fresh.Target = boss->GetGUID();
    fresh.TargetEntry = boss->GetEntry();
    fresh.Prep.Detail = role;
    fresh.Prep.X = best[0];
    fresh.Prep.Y = best[1];
    fresh.Prep.Z = best[2];
    return Issue(controller.OrderBoard(), bot, run.Group, PrepStep::Spot, now, std::move(fresh));
}

bool BotPrepOrders::PrePullOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    PrePullState const& prePull = PartyOf(*entry.Controller(), run).PrePull;
    uint32 const now = getMSTime();
    if (!prePull.WalkIn || prePull.Boss.IsEmpty() || !prePull.EndMs || run.Wipe || run.Ending
        || int32(now - prePull.EndMs) > int32(PREPULL_SPOT_GRACE_MS))
        return false;
    Creature* const boss = ObjectAccessor::GetCreature(*bot, prePull.Boss);
    if (!boss || !boss->IsAlive() || boss->IsInCombat())
        return false;

    Order* spot = OpenOf(entry.Controller()->OrderBoard(), bot->GetGUID(), PrepStep::Spot);
    if (!spot)
        spot = &GiveSpot(*entry.Controller(), bot, run, boss, now);

    BotOrder::PrepFields& at = spot->Prep;
    MotionMaster* const motion = bot->GetMotionMaster();
    if (bot->GetExactDist2d(at.X, at.Y) > PREPULL_SPOT_ARRIVED_YD)
    {
        if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !bot->isMoving())
            && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_prepull_spot"))
            motion->MovePoint(0, at.X, at.Y, at.Z, true);
    }
    else
    {
        if (!at.UsedMs)
            at.UsedMs = now ? now : 1;
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        BotAI::FaceForAction(bot, boss);
    }
    return true;
}

bool BotPrepOrders::PrePullNames(BotInstanceController& controller, Run const& run, ObjectGuid target)
{
    PrePullState const& prePull = PartyOf(controller, run).PrePull;
    return prePull.Boss == target || prePull.Done == target;
}

bool BotPrepOrders::PrePullDone(BotInstanceController& controller, Run const& run, ObjectGuid target)
{
    return PartyOf(controller, run).PrePull.Done == target;
}

bool BotPrepOrders::OpenerWindow(BotInstanceController& controller, Run const& run, ObjectGuid creature, uint32 now)
{
    PrePullState const& prePull = PartyOf(controller, run).PrePull;
    return !prePull.Boss.IsEmpty() && prePull.Boss == creature && BotPrePull::OpenerWindow(prePull.StartMs, prePull.LandMs, now);
}

bool BotPrepOrders::PrePullOf(Player* bot, ObjectGuid& boss, uint32& landMs)
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run)
        return false;
    PrePullState const& prePull = PartyOf(*run.Controller(), *run).PrePull;
    if (prePull.Boss.IsEmpty() || !prePull.LandMs || int32(getMSTime() - prePull.LandMs) > 2000)
        return false;
    boss = prePull.Boss;
    landMs = prePull.LandMs;
    return true;
}
