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
#include "BotCarryOrders.h"
#include "BotPullApproachOrders.h"

namespace
{
    constexpr float BOT_DUNGEON_TRAIL_STEP_YD = 3.0f;
    constexpr size_t BOT_DUNGEON_TRAIL_POINTS = 24;
    /// How far past a boss's aggro radius the puller starts the pre-pull phase of a boss the guide walks into.
    constexpr float BOT_DUNGEON_PREPULL_REACH_YD = 15.0f;

    /// How often the puller re-reads the next boss of the guide for the cooldown reserve.
    constexpr uint32 BOT_DUNGEON_NEXT_BOSS_REFRESH_MS = 2000;
    /// The reach the next boss's live creature is searched in round the puller.
    constexpr float BOT_DUNGEON_NEXT_BOSS_SEARCH_YD = 400.0f;

    /// The counts as a JSON object, `{"max_engaged":12,...}`.
    std::string PullRefusalJson(std::map<std::string, uint32> const& counts)
    {
        std::string json = "{";
        for (std::pair<std::string const, uint32> const& count : counts)
            json += Trinity::StringFormat("{}{}:{}", json.size() > 1 ? "," : "", BotEvent::Quote(count.first), count.second);
        return json + "}";
    }
}


bool BotDungeonMgr::UpdatePuller(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (!PullerPrelude(bot, run, now))
        return false;

    if (!run.Pack.empty())
        return PullerFightPack(bot, run, now, movementOverridden);

    if (PullerPrePickHolds(bot, run, now, movementOverridden))
        return false;

    PullPick pick;
    if (std::optional<bool> const result = PullerPick(bot, run, now, movementOverridden, pick))
        return *result;

    return PullerCommit(bot, run, now, movementOverridden, pick);
}

bool BotDungeonMgr::PullerPrelude(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainGathering && (!bot->IsAlive() || run.Wipe || run.Ending || run.Pack.empty()))
        ChainEnd(bot, run, now, !bot->IsAlive() ? "tank_dead" : run.Wipe ? "wipe" : run.Ending ? "ending" : "pack_gone");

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
                if (!run.Pull.EngagedSeen.insert(creature->GetGUID()).second)
                    continue;
                RunRow("pull", "engaged", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
                    .Str("name", creature->GetName()).UInt("spawn_id", uint32(creature->GetSpawnId()))
                    .Str("guid", creature->GetGUID().ToString()).Str("victim", member->GetName())
                    .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
            }
        }
        if (!any)
            run.Pull.EngagedSeen.clear();
    }

    // The trash still alive round a guide order's boss as its encounter goes in progress, once per order.
    if (run.Guided && run.Guide)
        if (BotGuideStep const* const killStep = CurrentGuideStep(run))
            if (killStep->Action == BotGuideAction::Kill && run.Pull.BossPullTrashOrder != killStep->Order)
            {
                if (KillStepBossState(bot, run, *killStep) == uint32(IN_PROGRESS))
                {
                    run.Pull.BossPullTrashOrder = killStep->Order;
                    bool const point = killStep->HasWorldCoordinate && killStep->InstanceMap == run.MapId;
                    LogBossPullTrash(bot, run, *killStep, point ? killStep->WorldX : bot->GetPositionX(),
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
        if (BotGuideStep const* const current = CurrentGuideStep(run))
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
    if (!bot->IsInCombat() && bot->GetMapId() == run.MapId)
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

bool BotDungeonMgr::PullerFightPack(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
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
        return false;

    bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
        [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });
    if (!anyAlive)
        return false;

    // After a wipe regroup the committed pack is re-opened, not picked: the healers' hold runs here first, once
    // (it ends at once when a member is in combat). The hold is not time the party spent not fighting the pack.
    if (run.Prep.HealerHoldReopen)
    {
        if (HealerReadyHolds(bot, run, now, movementOverridden))
        {
            run.Pull.PackLastTickMs = 0;
            return false;
        }
        run.Prep.HealerHoldReopen = false;
    }

    // The carry lane deferred the pack behind a carry (`BotCarryOrders`: the walk to it has no way round a creature that
    // waits for its carry boss): no creature of it fights the party and every living one waits, so the pack is let go
    // until the lane releases it.
    uint32 carryWaiting = 0;
    uint32 carryOther = 0;
    if (!bot->IsInCombat() && !run.Carry.Waiting.empty())
        for (auto const& [guid, alive] : run.PackAlive)
            if (Creature* const creature = alive ? ObjectAccessor::GetCreature(*bot, guid) : nullptr; creature && creature->IsAlive())
                ++(BotCarryOrders::Waits(run, creature) && !FightsParty(creature, bot->GetGroup()) ? carryWaiting : carryOther);
    if (carryWaiting && !carryOther)
    {
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", "carry_waits")
            .UInt("waiting", carryWaiting).Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0).Emit();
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
            if (alive && run.Pick.PullSkip.insert(guid).second)
                if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                    RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                        .Str("name", member->GetName()).UInt("guide_step", run.Walk.GuideClockOrder)
                        .Str("reason", "unreachable").Emit();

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
        return false;
    }

    // The controller's walk plan of the pull (`BotPullApproachOrders`) owns the puller before the close-in watchdog and
    // the re-open below: its legs walk round what the pull does not take, open the pull, and on a chained pull draw
    // each creature of the gather. The plan is bounded by itself.
    if (run.Pull.Walk != Run::PullState::WalkPlanState::None)
        if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForBot(bot->GetGUID());
            controller && BotPullApproachOrders::Execute(*controller, bot, run, now, movementOverridden))
        {
            run.Pull.PackIdleMs = 0;
            run.Pull.PackLastTickMs = now;
            return false;
        }
    // A chained gather's stand after the walk's order closed: the stand lane keeps the puller while the pack compacts.
    if (run.Chain.StandAtMs && !movementOverridden)
        if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForBot(bot->GetGUID());
            controller && BotPullApproachOrders::Stand(*controller, bot, run, "fight"))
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
        if (live.MaxEngaged && live.Engaged >= live.MaxEngaged
            && std::none_of(run.Pack.begin(), run.Pack.end(),
                [&live](ObjectGuid const& guid) { return live.EngagedGuids.count(guid) != 0; }))
        {
            Creature* const nearest = NearestAlivePackMember(bot, run);
            RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("why", "engaged_elsewhere")
                .UInt("pull_n", run.Pulls).Real("seconds", (now - run.Pull.PackStartedMs) / 1000.0)
                .UInt("engaged", live.Engaged).UInt("entry", nearest ? nearest->GetEntry() : 0)
                .Str("name", nearest ? nearest->GetName() : std::string())
                .Real("distance", nearest ? bot->GetDistance(nearest) : 0.0f).Emit();

            run.Pack.clear();
            run.PackAlive.clear();
            run.Pull.PackClearedLogged = false;
            run.Pull.PackClearedMs = 0;
            run.Pull.PackStartedMs = 0;
            run.Pull.PackHealth.clear();
            run.Pull.PackIdleMs = 0;
            run.Pull.PackLastTickMs = 0;
            run.Pull.PackEngaged = false;
            run.Pull.PackWalkClear = false;
            run.Pull.PackRanged = false;
            run.Pick.RangedPullWalking = false;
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
                if (hp < prev && member->IsInCombat())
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

        if (engaged)
        {
            run.Pull.PackEngaged = true;
            run.Pull.PackIdleMs = 0;
        }
        else if (!elsewhere && !run.Shelter.ShelterSeek)
            run.Pull.PackIdleMs += dt;

        if (run.Pull.PackIdleMs >= timeoutMs)
        {
            Creature* const nearest = NearestAlivePackMember(bot, run);
            char const* const reason = !nearest ? "gone" : run.Pull.PackEngaged ? "disengaged" : "never_engaged";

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
                    if (!run.Pick.PullSkip.insert(guid).second)
                        continue;
                    if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                        RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                            .Str("name", member->GetName()).UInt("guide_step", run.Walk.GuideClockOrder)
                            .Str("reason", reason).Emit();
                }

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
            run.Pick.RangedPullWalking = false;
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
        if (run.Pick.RangedPullWalking)
            RangedPullWalkStep(bot, run);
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

bool BotDungeonMgr::PullerPrePickHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // Before the run's first pull, the party waits (bounded)
    // for its placers to put down their Refreshment Table / Soulwell and for the
    // gathered members to take from them - the walk and the pull alike.
    if (!run.Pulls && ConjureHolds(bot, run, now, movementOverridden))
        return true;

    if (!run.Pulls && EntryQuestHolds(bot, run, now, movementOverridden))
        return true;

    // Between pulls (the first, after a kill and after a wipe regroup alike) the party waits, bounded, for
    // its healers to stand at their rotation row's `ready` line: a raid that pulls the next boss with its
    // healers at a quarter of their mana loses it.
    if (HealerReadyHolds(bot, run, now, movementOverridden))
        return true;

    // While the party shelters from an instance hazard the tank opens no pack and does not walk on; the fight it is
    // in goes on from the shelter (`TankHoldsSpot`).
    if (ShelterSeeking(bot, run))
    {
        if (run.Guided)
            run.Walk.GuideProgressMs = now;
        return true;
    }

    // A boss the guide walks into (its encounter starts on its aggro radius, The Twin Fangs) gets its pre-pull phase
    // before the walk reaches it: the puller holds the countdown just outside the radius and opens on the boss after it.
    if (run.Guided && run.Guide)
        if (BotGuideStep const* const killStep = CurrentGuideStep(run); killStep && killStep->Action == BotGuideAction::Kill)
            for (uint32 const entry : killStep->NpcEntries())
            {
                Creature* const boss = bot->FindNearestCreature(entry, BOT_DUNGEON_PREPULL_REACH_YD + 30.0f);
                if (!boss || !IsEncounterBoss(boss) || boss->IsInCombat() || run.Prep.PrePullDone == boss->GetGUID()
                    || bot->GetExactDist2d(boss) > AggroRadius(boss, bot) + BOT_DUNGEON_PREPULL_REACH_YD
                    || BotCarryOrders::HoldsBoss(run, boss))
                    continue;
                if (run.Prep.PrePullBoss != boss->GetGUID() || !run.Prep.PrePullEndMs)
                {
                    run.Prep.PrePullWalkIn = killStep->HasWorldCoordinate;
                    run.Prep.PrePullCentreX = killStep->HasWorldCoordinate ? killStep->WorldX : boss->GetPositionX();
                    run.Prep.PrePullCentreY = killStep->HasWorldCoordinate ? killStep->WorldY : boss->GetPositionY();
                    run.Prep.PrePullHoldX = bot->GetPositionX();
                    run.Prep.PrePullHoldY = bot->GetPositionY();
                    run.Prep.PrePullHoldZ = bot->GetPositionZ();
                }
                if (PrePullHolds(bot, run, boss, now, movementOverridden))
                {
                    run.Walk.GuideProgressMs = now;
                    return true;
                }
                if (run.Prep.PrePullDone == boss->GetGUID() && !run.Wipe)
                    OpenOn(bot, boss, movementOverridden);
                break;
            }

    return false;
}

/// The run's throttled "held" row, shared by the proximity finder's hold and
/// the guided walk's density hold.
void BotDungeonMgr::EmitPullHeld(Player* bot, Run& run, uint32 now, PullDensity const& density, char const* why,
    char const* heldBy, float range)
{
    if (run.Pull.NoPackLogMs && getMSTimeDiff(run.Pull.NoPackLogMs, now) < BOT_DUNGEON_HOLD_RELOG_MS)
        return;

    run.Pull.NoPackLogMs = now;

    // "no fightable creature in range" is no longer the
    // only way to hold. When the candidates were there and the *density
    // gate* refused them all, the line says so - otherwise a run that is
    // simply too hurt, or already fighting three things, would read as an
    // empty room.
    // The `passes over` refusals counted since the last pull row go on this one.
    RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held")
        .Str("why", why).Str("picker", heldBy).Real("range", range)
        .UInt("engaged", density.Engaged).Real("puller_hp_pct", density.HealthPct)
        .Json("refused", PullRefusalJson(run.Pick.PullRefused)).Emit();
    run.Pick.PullRefused.clear();
}

/// A boss pull waits while its room holds a pack the density gate refuses, for at most
/// `Bot.Dungeon.PullTimeoutSeconds`; after that the boss is pulled with the room as it stands.
bool BotDungeonMgr::BossRoomHolds(Player* bot, Run& run, uint32 now, bool movementOverridden, PullDensity const& density)
{
    uint32 const holdMs = uint32(std::max(0, sBotConfig->Dungeon.PullTimeoutSeconds)) * 1000u;
    if (!run.Pull.BossRoomHoldSinceMs)
    {
        run.Pull.BossRoomHoldSinceMs = now ? now : 1;
        run.Pull.BossRoomHoldGaveUp = false;
    }

    if (!holdMs || getMSTimeDiff(run.Pull.BossRoomHoldSinceMs, now) >= holdMs)
    {
        if (!run.Pull.BossRoomHoldGaveUp)
        {
            run.Pull.BossRoomHoldGaveUp = true;
            RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "boss_room")
                .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(run.Pull.BossRoomHoldSinceMs, now) / 1000.0).Emit();
        }
        return false;
    }

    if (run.Guided)
        run.Walk.GuideProgressMs = now;
    HoldAnchor(bot, movementOverridden);
    EmitPullHeld(bot, run, now, density, "density", "boss_room", 0.0f);
    return true;
}

std::optional<bool> BotDungeonMgr::PullerPick(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    float const pullRangeYards = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    uint32 const pullRange = uint32(pullRangeYards);

    // No pack: pick the next one.
    std::vector<ObjectGuid>& pack = pick.Pack;
    Creature*& target = pick.Target;
    // Which pull path chose `target` (the pull row's `picker`): the guide's own
    // target, the guided walk's clear-the-way pick, or the proximity finder.
    char const*& picker = pick.Picker;
    run.Pull.PackLinked = 0;
    run.Pull.PackLinkedPuller = 0;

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

    if (density.MaxEngaged && density.Engaged >= density.MaxEngaged)
    {
        target = PickNextPack(bot, run, density, pack, pullRangeYards, /*onTheWay=*/false, nullptr, /*engagedOnly=*/true);
        if (target)
        {
            picker = "engaged";
            // The engaged pull commits to every creature fighting the party, not
            // only the linked pack of the one it opens on: the fight it finishes
            // before the walk goes on is all of them.
            for (ObjectGuid const& guid : density.EngagedGuids)
                if (std::find(pack.begin(), pack.end(), guid) == pack.end())
                    pack.push_back(guid);
        }
        else if (IsCrossing(bot))
            return false;
        else
        {
            uint32 const holdMs = uint32(std::max(0, sBotConfig->Dungeon.PullTimeoutSeconds)) * 1000u;
            if (!run.Pull.EngagedHoldSinceMs)
            {
                run.Pull.EngagedHoldSinceMs = now ? now : 1;
                run.Pull.EngagedHoldGaveUp = false;
            }

            if (!holdMs || getMSTimeDiff(run.Pull.EngagedHoldSinceMs, now) < holdMs)
            {
                // The party is fighting, not stuck: the guide walk's progress
                // clock is kept, as it is for a pack in hand.
                if (run.Guided)
                    run.Walk.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                EmitPullHeld(bot, run, now, density, "engaged", "engaged", pullRangeYards);
                return false;
            }

            if (!run.Pull.EngagedHoldGaveUp)
            {
                run.Pull.EngagedHoldGaveUp = true;
                RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "engaged")
                    .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(run.Pull.EngagedHoldSinceMs, now) / 1000.0).Emit();
            }
        }
    }
    else
    {
        run.Pull.EngagedHoldSinceMs = 0;
        run.Pull.EngagedHoldGaveUp = false;
    }

    // A guided run takes its next step - and then
    // its next target - from the compiled dungeon guide. The party walks to the
    // step's own point (the coordinate the compiler resolved onto this instance
    // map) and pulls the creature the step names; a step that names none, or one
    // no spawn of which is in range, falls through to the proximity picker, so a
    // guide step can never stop the run dead.
    if (!target && run.Guided)
        if (std::optional<bool> const result = PullerGuideWalk(bot, run, now, movementOverridden, pick))
            return result;

    if (!target)
    {
        target = PickNextPack(bot, run, density, pack, pullRangeYards);
        if (target)
            picker = "proximity";

        // An encounter boss the proximity finder heads waits for its room as a guide head does (`PickGuideTarget`).
        if (target && IsEncounterBoss(target))
        {
            std::vector<ObjectGuid> roomPack;
            bool refused = false;
            if (Creature* trash = PickBossRoomTrash(bot, run, target, pack, density, roomPack, refused))
            {
                target = trash;
                pack = std::move(roomPack);
                picker = "boss_room";
            }
            else if (refused && BossRoomHolds(bot, run, now, movementOverridden, density))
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
    if (!target && !IsCrossing(bot) && !CurrentGuideStep(run) && RouteFallbackEnabled()
        && AdvanceRoute(bot, run, now, movementOverridden, leftRun))
        return leftRun;

    if (!target)
    {
        EmitPullHeld(bot, run, now, density, density.Refused ? "density" : "no_candidate", "proximity", float(pullRange));
        return false;
    }

    return std::nullopt;
}

std::optional<bool> BotDungeonMgr::PullerGuideWalk(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    Creature*& target = pick.Target;
    std::vector<ObjectGuid>& pack = pick.Pack;
    char const*& picker = pick.Picker;
    PullDensity const& density = pick.Density;
    float const walkClearRange = std::max(0.0f, sBotConfig->Dungeon.WalkClearRange);

    BotGuideStep const* step = CurrentGuideStep(run);
    uint32 const walkTimeoutMs = uint32(std::max(0, sBotConfig->Dungeon.GuideWalkTimeoutSeconds)) * 1000u;

    // Several rows can be disposed of in one tick (a row the party already
    // stands on whose arrive-hold has run out, a row whose point cannot be
    // reached), so the selection loops - bounded, so a broken guide can never
    // chase the run down its whole length in a single tick.
    for (uint32 guard = 0; step && guard < 8; ++guard)
    {
        // Entering an order starts its give-up clocks, and says the rows of
        // the order the run can never satisfy (the guide's own quest
        // interactions) once - skipped as done, named, not waited on.
        if (run.Walk.GuideClockOrder != step->Order)
        {
            for (BotGuideStep const& row : run.Guide->Steps)
                if (row.Order == step->Order && IsUncompletableGuideStep(row) && !run.Walk.GuideOnlyFalse.count(row.StepId))
                    LogSkippedGuideRow(bot, run, row);

            run.Walk.GuideClockOrder = step->Order;
            run.Pick.PullSkip.clear();
            run.Walk.GuideStepMs = now;
            run.Walk.GuideProgressMs = now;
            run.Walk.GuideBestDistance = 0.0f;

            // The step's point height is resolved (and its Guide.step.point_z row written) when the run
            // enters the order, also for a step already done on entry (a boss the walk-clear pulled earlier).
            if (step->HasWorldCoordinate && step->InstanceMap == run.MapId)
            {
                float entryZ = 0.0f;
                GuideStepZ(bot, run, *step, entryZ);
            }
        }

        // The orders of a compiled guide are its
        // instructions, and an instruction whose point is not in *this*
        // instance cannot be followed - the party would be walked across the
        // map to a coordinate that belongs to another one (or to a
        // pre-instance placeholder resolved onto the wrong map). It is named
        // and stepped over exactly like the un-satisfiable rows above, and
        // *before* the step is announced or walked, so it never becomes what
        // the party marches to and never becomes the point the target search
        // probes from. Whole orders are stepped over together: a compiled
        // order's actionable rows and its tactics all carry the one `|goto`
        // the compiler resolved, so a row outside the instance speaks for its
        // order.
        float outOfInstanceYards = 0.0f;
        if (!GuideStepInsideInstance(run, *step, outOfInstanceYards))
        {
            LogOutOfInstanceGuideRow(bot, run, *step, outOfInstanceYards);
            AdvanceGuide(bot, run);
            step = CurrentGuideStep(run);
            continue;
        }

        // Say the step *before* asking whether it is already done: an order
        // the run arrives at already satisfied (the kill happened while the
        // cursor sat on an earlier order) is still the guide's next
        // instruction, and would otherwise be finished silently (a duplicated
        // `kill Lord Overheat` order whose objective is complete announces itself like every other order).
        AnnounceGuideStep(run, *step, bot);

        DungeonEncounterEntry const* doneEncounter = nullptr;
        if (GuideStepDone(bot, run, *step, now, doneEncounter))
        {
            auto doneRow = DungeonGuideRow("done", bot, run.Guide->Key, *step, run.Group, run.InstanceId);
            doneRow.UInt("ms", run.Walk.GuideStepMs ? getMSTimeDiff(run.Walk.GuideStepMs, now) : 0);
            // An order linked to an instance boss is done by that encounter reaching DONE.
            if (doneEncounter)
                doneRow.UInt("encounter", doneEncounter->ID).Str("encounter_name", doneEncounter->Name[LOCALE_enUS]).Str("by", "encounter");
            doneRow.Emit();

            AdvanceGuide(bot, run);
            step = CurrentGuideStep(run);
            continue;
        }

        // An order whose bosses this instance holds out of reach (a raid finder wing's instance holds only the
        // wing's bosses; a gated boss) is not walked to: it is named and stepped over.
        {
            uint32 lockedBoss = 0;
            if (GuideOrderEncounterLocked(bot, run, *step, lockedBoss))
            {
                DungeonGuideRow("failed", bot, run.Guide->Key, *step, run.Group, run.InstanceId)
                    .Str("reason", "encounter_not_engageable").UInt("boss", lockedBoss).Str("then", "skipped").Emit();
                AdvanceGuide(bot, run);
                step = CurrentGuideStep(run);
                continue;
            }
        }

        // The bounded give-ups: a point the party cannot
        // get any closer to, and a row with no point at all (a target-only
        // `kill`), after `Bot.Dungeon.GuideWalkTimeoutSeconds` without
        // progress. Named, and the cursor moves on - a guide row may never
        // hold the run for ever.
        {
            // A linked order's boss in progress is the party's progress.
            InstanceScript* linkedScript = nullptr;
            uint32 linkedBoss = 0;
            if (GuideLinkedEncounter(bot, run, *step, linkedScript, linkedBoss) && linkedScript->GetBossState(linkedBoss) == IN_PROGRESS)
            {
                run.Walk.GuideProgressMs = now;
                run.Walk.GuideStepMs = now;
            }
        }

        if (walkTimeoutMs && run.Walk.GuideStepMs)
        {
            bool const noPoint = !step->HasWorldCoordinate || step->InstanceMap != run.MapId;
            uint32 const idleSince = noPoint ? run.Walk.GuideStepMs : run.Walk.GuideProgressMs;

            if (idleSince && now - idleSince >= walkTimeoutMs)
            {
                DungeonGuideRow("failed", bot, run.Guide->Key, *step, run.Group, run.InstanceId)
                    .Str("reason", noPoint ? "no_point_target_absent" : "no_progress")
                    .Real("idle_s", (now - idleSince) / 1000.0).Str("then", "gave_up").Emit();

                AdvanceGuide(bot, run);
                step = CurrentGuideStep(run);
                continue;
            }
        }

        // The run asks its *party hold* before it walks. A
        // real player who cannot follow stops the march where it stands -
        // the walk is as much an advance as the pull is, and "not move
        // anymore until the player comes closer" is about exactly this -
        // while a *bot* straggler has never held the walk and still does not
        // (`PartyHoldHolds`' own `beforeWalk` rule).
        switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/true, movementOverridden))
        {
            case PartyHoldDecision::Advance:
                break;
            case PartyHoldDecision::Hold:
                return false;
            case PartyHoldDecision::Left:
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
        // A dungeon gate (`bot_dungeon_gate`) holds the step that kills its boss: the walk and the walk
        // clear aim at the gate's next spawn, and the member nearest it uses it.
        // A boon (`bot_dungeon_boon`) of the step the controller decided the party uses first: the walk aims at its
        // spawn and the controller's boon order has a member able to use it use it.
        GateTarget gate;
        BoonTarget boon;
        bool const boonActive = BoonOf(bot, run, *step, now, boon);
        bool const gateActive = !boonActive && GateEval(bot, run, *step, now, gate);
        bool const useActive = boonActive || gateActive;
        bool const useArrived = boonActive ? boon.Arrived : gate.Arrived;
        BotGuideStep const& walkStep = SpawnAnchoredStep(bot, run, *step);

        // A run with a pull route pulls the route's next pack, in route order, before the walk goes on: the walk
        // reaches the route's packs, and the walk clear below takes only route creatures. A density refusal holds the
        // walk as the walk clear's does. A boon the party needs is used first (the walk clear still takes what stands
        // on its way).
        if (!boonActive && !IsCrossing(bot))
        {
            uint32 refusedRoute = 0;
            target = PickRoutePull(bot, run, density, pack, refusedRoute);
            if (target)
            {
                HoldAnchor(bot, movementOverridden);
                picker = "route";
                break;
            }
            if (IsCrossing(bot))
                return false;
            if (refusedRoute && !run.Pull.EngagedHoldGaveUp)
            {
                run.Walk.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                EmitPullHeld(bot, run, now, density, "density", "route", 0.0f);
                return false;
            }
        }
        if (walkClearRange > 0.0f && !IsCrossing(bot) && (useActive ? !useArrived : GuideStepAhead(bot, run, walkStep)))
        {
            uint32 refusedOnTheWay = 0;
            target = PickNextPack(bot, run, density, pack, walkClearRange, /*onTheWay=*/true, &refusedOnTheWay);

            if (target)
            {
                // The walk's point move is still in flight from earlier
                // ticks: stop it here, so the gather hold below waits with
                // the puller standing in front of the pack, not walking in.
                HoldAnchor(bot, movementOverridden);
                picker = "walk_clear";
                break;
            }

            // A navigation-link hop took the tick.
            if (IsCrossing(bot))
                return false;

            // Only a refusal that ends by itself holds the walk (the puller's
            // health, the creatures already fighting the party), and while
            // it holds the party is fighting or healing, not stuck: the
            // walk's progress clock is kept, as it is for a pack in hand. A
            // crowded cluster (`max_nearby`) stays crowded, so it is not
            // counted and the walk goes on as it did before the walk clear.
            // Once the engaged hold's bound is spent (creatures
            // fighting the party that nobody can reach), the walk goes on.
            if (refusedOnTheWay && !run.Pull.EngagedHoldGaveUp)
            {
                run.Walk.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                EmitPullHeld(bot, run, now, density, "density", "walk_clear", walkClearRange);
                return false;
            }
        }

        // On a shelter in the calm the tank starts the walk only when the next shelter along the path is reached
        // before the hazard; until then it holds where it stands.
        if (ShelterLeaveHolds(bot, run, now, nullptr))
        {
            run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            return false;
        }

        // The step's encounter boss waits for its room before the walk reaches it: the walk's point can stand
        // inside the boss's reach, so the room's trash is pulled from where the walk is once the boss is near. The
        // step's own `path` waypoints are walked first: each leads the walk clear to a pack of its own, and the room
        // is the last leg's.
        if (!useActive && !IsCrossing(bot) && &GuideWalkTarget(run, walkStep) == &walkStep)
        {
            bool refused = false;
            Creature* const trash = PickBossRoomTrashAhead(bot, run, walkStep, density, pack, refused);
            if (trash)
            {
                HoldAnchor(bot, movementOverridden);
                target = trash;
                picker = "boss_room";
                break;
            }
            if (IsCrossing(bot))
                return false;
            if (refused && BossRoomHolds(bot, run, now, movementOverridden, density))
                return false;
        }

        if (boonActive ? BoonWalk(bot, run, boon, now, movementOverridden)
            : gateActive ? GateAct(bot, run, gate, now, movementOverridden) : WalkToGuideStep(bot, run, walkStep, now, movementOverridden))
            return false;

        bool bossRoom = false;
        bool bossRoomHold = false;
        target = PickGuideTarget(bot, run, walkStep, density, pack, &bossRoom, &bossRoomHold);
        // The carry lane holds a boss whose carried pulls still live (`BotCarryOrders`): their gather pulls it.
        if (target && BotCarryOrders::HoldsBoss(run, target))
        {
            HoldAnchor(bot, movementOverridden);
            return false;
        }
        // The boss's room holds a pack the density gate refused: the boss waits with it, bounded.
        if (target && bossRoomHold && BossRoomHolds(bot, run, now, movementOverridden, density))
            return false;
        if (target)
            picker = bossRoom ? "boss_room" : "guide";
        // A navigation-link hop toward a guide head took the tick.
        else if (IsCrossing(bot))
            return false;
        break;
    }

    return std::nullopt;
}

bool BotDungeonMgr::PullerCommit(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)
{
    std::vector<ObjectGuid>& pack = pick.Pack;
    Creature*& target = pick.Target;
    char const*& picker = pick.Picker;
    PullDensity const& density = pick.Density;

    // The run's *party hold*, in one place: the pull
    // waits for the party. A person in it is waited for on her own terms - closer
    // (she has to be able to follow), called back in party chat, and waited out
    // for minutes before the run gives up - and a bot straggler on the gather
    // terms it has always had: 30 yd and 45 s, after which the pull opens without
    // it and the assist re-acquires whoever catches up. Both live in
    // `PartyHoldHolds`, asked here at the gather check's place.
    switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/false, movementOverridden,
        /*engaged=*/std::string_view(picker) == "engaged"))
    {
        case PartyHoldDecision::Advance:
            break;
        case PartyHoldDecision::Hold:
            return false;
        case PartyHoldDecision::Left:
            return true;
    }

    run.Gather.WaitLogMs = 0;
    run.Pull.NoPackLogMs = 0;
    run.Pull.BossRoomHoldSinceMs = 0;
    run.Pull.BossRoomHoldGaveUp = false;

    // On a shelter in the calm the tank opens a pack only when the walk to it and back ends before the hazard.
    if (std::string_view(picker) != "engaged" && ShelterLeaveHolds(bot, run, now, target))
    {
        if (run.Guided)
            run.Walk.GuideProgressMs = now;
        HoldAnchor(bot, movementOverridden);
        return false;
    }

    // A patrol or wanderer whose path or wander area reaches the planned fight is pulled alone first when it
    // stands clear of everything else, or the pull waits for it to walk away. A fight already under way is not held.
    if (std::string_view(picker) != "engaged")
    {
        if (!PatrolGate(bot, run, density, target, pack, picker, now))
        {
            if (run.Guided)
                run.Walk.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            return false;
        }
    }
    run.Pick.PatrolWaitRoamer = ObjectGuid::Empty;
    run.Pick.PatrolWaitSinceMs = 0;
    run.Pick.PatrolWaitEvalMs = 0;
    run.Pick.PatrolWaitTotalSinceMs = 0;
    run.Pick.PatrolWaitDone.clear();
    run.Pick.PatrolInPack.clear();

    // A boss pull opens after the pre-pull phase: the countdown, the members' openers timed to land at the pull.
    if (std::string_view(picker) != "engaged")
        if (Creature* const boss = target->ToCreature(); boss && IsEncounterBoss(boss) && !boss->IsInCombat()
            && ((run.Prep.PrePullBoss == boss->GetGUID() && run.Prep.PrePullEndMs) || !(run.Prep.PrePullWalkIn = false))
            && PrePullHolds(bot, run, boss, now, movementOverridden))
        {
            if (run.Guided)
                run.Walk.GuideProgressMs = now;
            return false;
        }

    // The pack the pull commits to holds only the creatures the puller can reach - the head's own reach
    // test, once per commit, on every other member (the creatures already fighting the party are kept: they are in
    // the fight whatever the pull does). The re-open (`NearestAlivePackMember`) never opens on one left out.
    DropUnreachableMembers(bot, run, target, pack, density.EngagedGuids);

    // The controller plans how the puller reaches the pull (`BotPullApproachOrders`): the walk round what the pull does
    // not take, and a chained pull's gather (never while the party fights already). Not on an engaged pick nor a
    // ranged pull.
    bool const walkPlan = std::string_view(picker) != "engaged" && run.Pick.RangedPullTarget != target->GetGUID()
        && !run.Chain.ChainGathering;
    if (walkPlan)
    {
        bool fighting = false;
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMapId() == run.MapId
                    && member->IsAlive() && member->IsInCombat())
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
    run.Pull.PackWalkClear = std::string_view(picker) == "walk_clear" || std::string_view(picker) == "route";
    if (std::string_view(picker) == "guide")
        run.Pull.PackLinked = run.Pull.PackLinkedPuller = uint32(run.Pack.size());

    // The gather state at the moment the pull opens, and the committed pack by spawn id.
    float gatherWorstYd = 0.0f;
    std::string gatherWorstName;
    bool gatherAllSight = true;
    uint32 gatherLiving = 0;
    MeasureGather(bot, run, gatherWorstYd, gatherWorstName, gatherAllSight, gatherLiving);
    std::string packSpawns;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
            packSpawns += Trinity::StringFormat("{}{}", packSpawns.empty() ? "" : ",", member->GetSpawnId());

    std::string healerManaName;
    float const healerMana = HealerManaFloor(bot, run, healerManaName);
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
    char const* const healerGate = partyInCombat ? "in_combat" : run.Prep.HealerHoldSpentPull + 1 == run.Pulls ? "gave_up" : "ready";
    // The boss pull after a countdown was announced when the countdown began.
    if (run.Prep.PrePullDone != target->GetGUID())
        Announce(run, "Pull", bot->GetName() + " pulls the next pack", 2);
    RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "pulling").Str("picker", picker).UInt("entry", target->GetEntry())
        .Str("name", target->GetName()).UInt("pack", run.Pack.size()).UInt("linked", run.Pull.PackLinked)
        .UInt("linked_puller_pool", run.Pull.PackLinkedPuller).UInt("pull_n", run.Pulls)
        .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY())
        .Real("target_yd", bot->GetDistance(target)).Real("tank_hp_pct", bot->GetHealthPct())
        .Real("gather_worst_yd", gatherWorstYd).Str("gather_worst", gatherWorstName).Bool("gather_all_sight", gatherAllSight)
        .UInt("gather_living", gatherLiving).Real("gather_radius", std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius))
        .Bool("gather_timed_out", run.Gather.PullGather.TimedOut).Str("pack_spawns", packSpawns)
        .Real("healer_mana_min", healerMana).Str("healer_mana_min_name", healerManaName)
        .Str("healer_gate", healerGate).UInt("healers_not_ready", healersNotReady)
        .Json("refused", PullRefusalJson(run.Pick.PullRefused)).Emit();
    run.Pick.PullRefused.clear();

    run.Pull.AddsSeen.clear();
    PickHoldSpot(bot, run, target);

    // A ranged pull: the tank's taunt brings the creature to where the party stands, and the tank does not walk to it.
    run.Pull.PackRanged = run.Pick.RangedPullTarget == target->GetGUID();
    run.Pick.RangedPullTarget = ObjectGuid::Empty;
    if (run.Pull.PackRanged)
    {
        run.Pull.PackWalkClear = true;
        run.Pick.RangedPullDone.insert(target->GetGUID());
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        if (run.Pick.RangedPullPointTarget == target->GetGUID())
        {
            run.Pick.RangedPullPointTarget = ObjectGuid::Empty;
            run.Pick.RangedPullWalking = true;
            TC_LOG_INFO("bots", "Bot '{}' ranged pull: {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) out of sight, walking to the sight point ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd away",
                bot->GetName(), target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
                target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), run.Pick.RangedPullX, run.Pick.RangedPullY, run.Pick.RangedPullZ,
                bot->GetExactDist(run.Pick.RangedPullX, run.Pick.RangedPullY, run.Pick.RangedPullZ));
            RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "walking")
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).Real("target_yd", bot->GetExactDist(target))
                .Real("x", run.Pick.RangedPullX).Real("y", run.Pick.RangedPullY).Real("z", run.Pick.RangedPullZ)
                .Real("point_yd", bot->GetExactDist(run.Pick.RangedPullX, run.Pick.RangedPullY, run.Pick.RangedPullZ)).Emit();
            RangedPullWalkStep(bot, run);
            return false;
        }
        run.Pick.RangedPullWalking = false;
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
