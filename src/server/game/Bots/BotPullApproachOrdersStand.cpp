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

// BotPullApproachOrders: the fight at a gather's stand - the tank's steps there, the creatures that summon and the ones that imprison a member.

#include "BotPullApproachOrders.h"
#include "BotAI.h"
#include "BotBossFloorOrders.h"
#include "BotCarryRules.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotFloor.h"
#include "BotForcesOrders.h"
#include "BotGateOrders.h"
#include "BotGatherCapacity.h"
#include "BotHazardMgr.h"
#include "BotHealerReach.h"
#include "BotHeldMember.h"
#include "BotHoldOrders.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotLedgeRules.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPaceRules.h"
#include "BotPatrolRules.h"
#include "BotPullApproach.h"
#include "BotPullApproachInternal.h"
#include "BotPullChainOrders.h"
#include "BotPullChainRules.h"
#include "BotPullerOrders.h"
#include "BotPullJail.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotSteer.h"
#include "BotTankOrders.h"
#include "BotTankRelief.h"
#include "BotTankTools.h"
#include "BotTargetPlanner.h"
#include "BotWakeGate.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

using namespace BotPullApproachDetail;

namespace BotPullApproachDetail
{
    Player* StandHealer(Player* tank)
    {
        Group* const group = tank->GetGroup();
        if (!group)
            return nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive()
                && member->GetMap() == tank->GetMap() && sBotRotationMgr->IsPartyHealer(member))
                return member;
        return nullptr;
    }

    std::set<uint32> CastsOf(Creature const* creature)
    {
        std::set<uint32> spells;
        for (uint32 const spell : creature->m_spells)
            if (spell)
                spells.insert(spell);
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
                spells.insert(holder.action.cast.spell);
        return spells;
    }
}

namespace
{
    using Run = BotInstanceController::Run;
    using WalkPlanState = Run::PullState::WalkPlanState;

    /// The stand lane runs over a chained gather's stand's first `STAND_LANE_MS` (the `stand_pack` row with it).
    constexpr uint32 STAND_LANE_MS = 60000;
    constexpr uint32 STAND_PACK_ROW_MS = 500;
    constexpr float STAND_PACK_NEAR_YD = 8.0f;
    constexpr std::size_t STAND_PACK_FAR_LISTED = 5;
    /// The creatures fighting the party within this of the tank are the stand's (a farther one is another fight).
    constexpr float STAND_SCAN_YD = 60.0f;
    /// Compaction: while a creature coming to the tank stands farther than `BotPullChainRules::COMPACT_NEAR_YD` and out of its own reach, or the coming creatures'
    /// spread round their centroid is above `STAND_COMPACT_SPREAD_YD`, the tank takes a `STAND_STEP_YD` side or back step at
    /// `STAND_STEP_SPEED` every `STAND_STEP_GAP_MS` (the reference Brewmaster: 2.1 yd/s at its stand, 51% of its moving samples
    /// strafing and 44% backing, about 7 yd net in 7 s), within `STAND_DRIFT_YD` of where the stand began, over the stand's first
    /// `STAND_COMPACT_MS`.
    constexpr float STAND_COMPACT_SPREAD_YD = 3.0f;
    constexpr float STAND_STEP_YD = 2.0f;
    constexpr float STAND_STEP_SPEED = 3.0f;
    constexpr uint32 STAND_STEP_GAP_MS = 1000;
    constexpr uint32 STAND_STEP_MAX_MS = 2000;
    constexpr uint32 STAND_STEP_START_MS = 300;
    constexpr float STAND_DRIFT_YD = 10.0f;
    constexpr uint32 STAND_COMPACT_MS = 25000;
    /// The stack point: an immobile creature fighting the party (a kill-first summon such as Starvation Effigy, a rooted one)
    /// within `STAND_ANCHOR_YD` of the tank, or a caster standing still `STAND_CASTER_STILL_MS` at `STAND_CASTER_MIN_YD` to
    /// `STAND_CASTER_MAX_YD` from it, is where the tank takes the pack: it walks there in steps of `STAND_STACK_STEP_YD` at
    /// `STAND_STACK_SPEED`, facing the pack, and holds within `STAND_ANCHOR_REACH_YD` of the immobile creature (the reference
    /// Brewmaster walks its pack onto the Effigy at 2-5 yd/s and holds 2.2 yd from it) or `STAND_CASTER_REACH_YD` of the
    /// caster. A walk ends after `STAND_ANCHOR_MAX_MS`. The spot beside an immobile creature is the cheapest safe one at
    /// `STAND_STACK_REACHES_YD` from it, picked again when a ground area covers it; a step that cannot go straight turns up to 67.5
    /// degrees, and with no safe step the tank crosses the ground area on the way while its health is above
    /// `STAND_CROSS_HEALTH_PCT`. A creature not reached is walked to again after `STAND_ANCHOR_RETRY_MS`, as long as it lives.
    constexpr float STAND_ANCHOR_YD = 30.0f;
    constexpr float STAND_ANCHOR_REACH_YD = 2.5f;
    constexpr float STAND_ANCHOR_DRIFT_YD = 4.0f;
    constexpr float STAND_CASTER_MIN_YD = 8.0f;
    constexpr float STAND_CASTER_MAX_YD = 25.0f;
    constexpr float STAND_CASTER_REACH_YD = 5.0f;
    constexpr uint32 STAND_CASTER_STILL_MS = 2000;
    /// A caster with an escort (`BotCasterEscort`) walks in after its next interrupt: the tank goes to it only when it has stood this long.
    constexpr uint32 STAND_CASTER_ESCORTED_MS = 8000;
    /// Two immobile creatures at most twice this apart are held between them, both in the cleave.
    constexpr float STAND_BETWEEN_YD = 7.0f;
    constexpr float STAND_STACK_STEP_YD = 4.0f;
    constexpr float STAND_STACK_SPEED = 4.5f;
    constexpr uint32 STAND_ANCHOR_MAX_MS = 12000;
    constexpr uint32 STAND_ANCHOR_RETRY_MS = 1000;
    constexpr float STAND_STACK_REACHES_YD[] = { STAND_ANCHOR_REACH_YD, 4.0f, 5.5f, 7.0f, 8.5f };
    /// How much farther from a healer that does not see the tank now a step to an immobile creature takes it: the healer runs that in two seconds.
    constexpr float STAND_HEALER_LAG_YD = 14.0f;
    /// The steps out of the ground areas on the way to the stack point: the first that ends out of all of them.
    constexpr float STAND_CROSS_STEPS_YD[] = { 3.0f, 4.5f, 6.0f, 7.5f, 9.0f };
    constexpr float STAND_CROSS_HEALTH_PCT = 60.0f;
    /// A lane tick within this is current.
    constexpr uint32 STAND_LANE_LIVE_MS = 1000;
    /// A lasting ground area under the tank (Rotten Ground) is stepped out of to the spot out of every ground area, at
    /// `STAND_GROUND_RINGS_YD` from the tank, nearest the stack point (the stand's origin when none), facing the pack: a
    /// backpedal at `STAND_GROUND_SPEED`, a side or forward step at the run speed; with no spot out of every area, to the spot
    /// in the fewest of them.
    constexpr float STAND_GROUND_RINGS_YD[] = { 2.5f, 4.0f, 5.5f, 7.0f, 9.0f };
    constexpr float STAND_GROUND_SPEED = 4.5f;
    /// A step's end stays within this of the party's healer, in its sight.
    constexpr float STAND_HEALER_YD = 30.0f;
    /// The lane holds the tank (no chase) while a creature that walks fights the party within this of it.
    constexpr float STAND_HOLD_YD = 10.0f;
    /// The patrols' walks are read this often, a search that found no clear place is asked again after this, and the tank is at the place it
    /// takes the fight to within this.
    constexpr uint32 PATROL_READ_MS = 1000;
    constexpr uint32 PATROL_NONE_MS = 5000;
    constexpr float PATROL_THERE_YD = 1.5f;
    /// The step that leads a jailer off a held member: how often it is asked, its lengths and directions, and how long it lasts at most.
    constexpr uint32 PRISON_READ_MS = 200;
    constexpr float PRISON_STEP_YD = 4.0f;
    constexpr float PRISON_STEP_MAX_YD = 24.0f;
    constexpr uint32 PRISON_STEP_ANGLES = 16;
    constexpr uint32 PRISON_STEP_MAX_MS = 4000;

    enum class StandUnitKind : uint8 { Coming, StandOff, Immobile, Held };

    struct StandUnit
    {
        Creature* C = nullptr;
        float Yd = 0.0f;
        StandUnitKind Kind = StandUnitKind::Coming;
    };

    char StandKindChar(StandUnitKind kind)
    {
        switch (kind)
        {
            case StandUnitKind::Coming: return 'c';
            case StandUnitKind::StandOff: return 'o';
            case StandUnitKind::Immobile: return 'i';
            case StandUnitKind::Held: return 'h';
        }
        return '?';
    }

    /// Whether \a creature never walks to the party: a totem, a kill-first creature (the guide's summons that cast where
    /// they stand) that is not moving, or \a ender, fought in the area round it. A creature a member's root holds is held, not immobile: it
    /// walks again when it ends.
    bool StandImmobile(Player const* tank, Creature const* creature, ObjectGuid ender)
    {
        return creature->IsTotem() || creature->GetGUID() == ender || (BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry()) && !creature->isMoving());
    }

    /// The living creatures fighting the party round the tank at its stand: the run's pack and the creatures holding the tank
    /// on their threat list (a summon such as Starvation Effigy is no pack creature), each with its kind: coming to the tank,
    /// standing off (still for `STAND_CASTER_STILL_MS` beyond `STAND_PACK_NEAR_YD`), immobile, or held (stunned, feared).
    std::vector<StandUnit> StandUnits(Player* tank, Run const& run, BotTankOrders::StandStepState& state, uint32 now)
    {
        Group const* const group = tank->GetGroup();
        ObjectGuid const ender = BotShelterOrders::EnderOf(tank->GetMap());
        std::vector<StandUnit> units;
        auto const add = [&](Creature* creature)
        {
            if (!creature || !creature->IsAlive() || !creature->IsInWorld() || creature->GetMap() != tank->GetMap()
                || std::any_of(units.begin(), units.end(), [creature](StandUnit const& u) { return u.C == creature; })
                || !BotWakeGate::FightsParty(creature, group))
                return;
            float const yd = tank->GetExactDist2d(creature);
            if (yd > STAND_SCAN_YD)
                return;
            StandUnit unit{ creature, yd, StandUnitKind::Coming };
            if (StandImmobile(tank, creature, ender))
                unit.Kind = StandUnitKind::Immobile;
            else if (creature->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
                unit.Kind = StandUnitKind::Held;
            else if (yd > STAND_PACK_NEAR_YD && !creature->isMoving())
            {
                auto const [it, fresh] = state.StillSince.try_emplace(creature->GetGUID(), now ? now : 1);
                if (!fresh && getMSTimeDiff(it->second, now) >= STAND_CASTER_STILL_MS)
                    unit.Kind = StandUnitKind::StandOff;
            }
            if (unit.Kind != StandUnitKind::StandOff && (creature->isMoving() || yd <= STAND_PACK_NEAR_YD))
                state.StillSince.erase(creature->GetGUID());
            units.push_back(unit);
        };
        for (ObjectGuid const& guid : run.Pack)
            add(ObjectAccessor::GetCreature(*tank, guid));
        for (auto const& [guid, reference] : tank->GetThreatManager().GetThreatenedByMeList())
            add(reference->GetOwner());
        return units;
    }

    /// A trash fight outside a gather stand's window that the lane runs in: an immobile kill-first creature within
    /// `STAND_ANCHOR_YD` of the tank, at least one other creature on the tank, no boss, no pull walk, and no creature on another
    /// member beyond `STAND_HOLD_YD` (the tank fetches it first).
    bool AnchorFight(Player* tank, Run const& run, std::vector<StandUnit> const& units)
    {
        if (!tank->IsInCombat() || run.Pull.Walk != WalkPlanState::None || run.Chain.ChainGathering || run.Wipe || run.Ending
            || BotEncounter::ActivePolicy(tank))
            return false;
        bool anchor = false, held = false;
        for (StandUnit const& u : units)
        {
            if (IsEncounterBoss(u.C))
                return false;
            Unit const* const victim = u.C->GetVictim();
            if (u.Kind == StandUnitKind::Immobile)
                anchor = anchor || (!u.C->IsTotem() && u.Yd <= STAND_ANCHOR_YD);
            else if (victim == tank)
                held = true;
            else if (victim && victim->IsPlayer() && u.Yd > STAND_HOLD_YD)
                return false;
        }
        return anchor && held;
    }

    /// Whether \a u, of a pack carried into its boss, stands off out of the members' reach while it casts what the party cannot let through: the
    /// tank walks to it with the boss.
    bool LeftCaster(Player* tank, Run const& run, StandUnit const& u)
    {
        if (run.Carry.Boss.IsEmpty() || u.Kind != StandUnitKind::StandOff || u.Yd < BotPullApproach::BRING_YD || IsEncounterBoss(u.C)
            || !BotPullApproach::GraveCaster(sBotRotationMgr->CasterCost(tank, u.C->GetGUID())))
            return false;
        Creature const* const boss = ObjectAccessor::GetCreature(*tank, run.Carry.Boss);
        return boss && boss->IsAlive() && BotWakeGate::FightsParty(boss, tank->GetGroup());
    }

    /// Whether the run is in a gather stand's lane window.
    bool StandWindow(Run const& run, uint32 now)
    {
        return run.Chain.StandAtMs && (run.Chain.ChainGathering || run.Chain.ChainFighting)
            && getMSTimeDiff(run.Chain.StandAtMs, now) <= STAND_LANE_MS;
    }

    /// Whether a stack point may be picked on \a guid now (`StandStepState::AnchorRetryMs`).
    bool AnchorOpen(BotTankOrders::StandStepState const& state, ObjectGuid guid, uint32 now)
    {
        auto const it = state.AnchorRetryMs.find(guid);
        return it == state.AnchorRetryMs.end() || (it->second && int32(now - it->second) >= 0);
    }

    /// The centroid of the units \a pick takes, and their mean distance to it; false when it takes none.
    template <typename Pick>
    bool StandCentroid(std::vector<StandUnit> const& units, Pick pick, float& cx, float& cy, float& spread)
    {
        cx = cy = spread = 0.0f;
        uint32 n = 0;
        for (StandUnit const& u : units)
            if (pick(u))
            {
                cx += u.C->GetPositionX();
                cy += u.C->GetPositionY();
                ++n;
            }
        if (!n)
            return false;
        cx /= float(n);
        cy /= float(n);
        for (StandUnit const& u : units)
            if (pick(u))
                spread += std::hypot(u.C->GetPositionX() - cx, u.C->GetPositionY() - cy);
        spread /= float(n);
        return true;
    }

    /// Whether the tank may step to (\a x, \a y, \a z): the ground there is the tank's floor and in its sight, outside every
    /// ground area round it, within `STAND_HEALER_YD` of the healer and in its sight, and clear of every creature not
    /// fighting the party.
    /// Why a step spot was refused (`StandSpotSafe`), counted for the lane's `compact_none` row.
    struct StandRefusals
    {
        uint32 Ground = 0, Hazard = 0, Healer = 0, Unengaged = 0, Drift = 0, Floor = 0;
    };

    template <typename Clear>
    bool StandSpotSafe(Player* tank, Clear const& clear, Player const* healer, std::vector<BotHazard::Hazard> const& hazards,
        float x, float y, float& z, StandRefusals* why = nullptr, Creature const* beside = nullptr, float healerLagYd = 0.5f)
    {
        StandRefusals none;
        StandRefusals& out = why ? *why : none;
        // A spot beside a creature the tank walks to in steps is on that creature's floor and in its sight; a step is on the tank's.
        WorldObject const* const from = beside ? static_cast<WorldObject const*>(beside) : tank;
        z = from->GetPositionZ();
        tank->UpdateAllowedPositionZ(x, y, z);
        if (std::fabs(z - from->GetPositionZ()) > 2.5f || !from->IsWithinLOS(x, y, z + 1.0f))
        {
            ++out.Ground;
            return false;
        }
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal || (!hazard.HasPoint && hazard.Source->ToUnit()))
                continue;
            float hx = 0.0f, hy = 0.0f;
            BotHazard::GetCentre(hazard, hx, hy);
            if (std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() + 0.5f)
            {
                ++out.Hazard;
                return false;
            }
        }
        // The healer's reach: within `STAND_HEALER_YD`, or no farther than the tank stands now and \a healerLagYd; in its sight, unless a
        // step with such a lag starts out of it already.
        if (healer && ((healer->GetExactDist2d(x, y) > STAND_HEALER_YD && healer->GetExactDist2d(x, y) > healer->GetExactDist2d(tank) + healerLagYd)
            || (!(healerLagYd > 0.5f && !healer->IsWithinLOSInMap(tank)) && !healer->GetMap()->isInLineOfSight(healer->GetPhaseShift(), healer->GetPositionX(), healer->GetPositionY(),
                healer->GetPositionZ() + 1.5f, x, y, z + 1.5f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))))
        {
            ++out.Healer;
            return false;
        }
        if (!clear(x, y, z))
        {
            ++out.Unengaged;
            return false;
        }
        if (BotFloor::StepRefused(tank, x, y, z))
        {
            ++out.Floor;
            return false;
        }
        return true;
    }

    /// The tank's step to (\a x, \a y, \a z) at \a speed, facing \a facing throughout: a side step or a backpedal when the
    /// step leads away from where it faces.
    bool StandLaunchStep(Player* tank, float x, float y, float z, float facing, float speed)
    {
        if (!BotAI::MayMoveBot(tank, MoveOwner::Run, "stand_step"))
            return false;
        // The step holds the tank's feet for its length as the posture's stand: the engage chase and the facing hold's
        // restored chase (which outrank the run's moves) would replace the point move on the next tick.
        if (BotAI* const ai = dynamic_cast<BotAI*>(tank->GetAI()))
            ai->ClaimMove(MoveOwner::Stand, "stand_step", getMSTime() + uint32(tank->GetExactDist2d(x, y) / speed * 1000.0f) + 200);
        float const angle = Position::NormalizeOrientation(facing);
        tank->SetOrientation(angle);
        tank->GetMotionMaster()->LaunchMoveSpline([x, y, z, angle, speed](Movement::MoveSplineInit& init)
        {
            init.MoveTo(x, y, z, true);
            init.SetOrientationFixed(true);
            init.SetFacing(angle);
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
        return true;
    }

    /// Whether the fight of \a tank is one that keeps clear of patrols (`BotPatrolRules::MovesFight`).
    bool PatrolLane(Player* tank, Run const& run)
    {
        if (!run.PullRoute.KeyLevel || !tank->IsInCombat() || run.Wipe || run.Ending)
            return false;
        BotPatrolRules::FightView fight;
        fight.Keystone = true;
        fight.Boss = BotEncounter::ActivePolicy(tank) != nullptr;
        fight.Draws = run.Pull.Walk != WalkPlanState::None && !run.Pull.WalkCollapseMs;
        for (auto const& [guid, combat] : tank->GetCombatManager().GetPvECombatRefs())
            if (Creature const* const creature = combat->GetOther(tank)->ToCreature(); creature && creature->IsAlive() && BotWakeGate::AnswersFight(creature))
                fight.Fought = true;
        fight.Opens = BotPullerOrders::Opens(tank, run);
        return BotPatrolRules::MovesFight(fight);
    }

    /// Whether a creature the party kills first where it stands fights within the stand's reach of \a tank.
    bool KillsOnTheSpot(Player* tank, Run const& run)
    {
        auto const stands = [&](Creature const* creature)
        {
            return creature && creature->IsAlive() && !creature->isMoving() && BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry())
                && tank->GetExactDist2d(creature) <= STAND_ANCHOR_YD;
        };
        return std::ranges::any_of(run.Pack, [&](ObjectGuid const& guid)
            { Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); return stands(creature) && BotWakeGate::FightsParty(creature, tank->GetGroup()); })
            || std::ranges::any_of(tank->GetThreatManager().GetThreatenedByMeList(), [&](auto const& entry) { return stands(entry.second->GetOwner()); });
    }

    /// Whether the patrols leave the stand lane's step to (\a x, \a y, \a z) open (`BotPatrolRules::StepKeepsClear`).
    bool PatrolKeeps(Player* tank, BotTankOrders::StandStepState const& state, uint32 now, float x, float y, float z, bool leaves)
    {
        if (!state.PatrolMs || getMSTimeDiff(state.PatrolMs, now) > 2 * PATROL_READ_MS)
            return true;
        return BotPatrolRules::StepKeepsClear(state.PatrolSec, BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, x, y, z, nullptr, true), leaves);
    }
}

namespace
{
    /// The tank pulls a creature that stands off (a caster in its spot) to its stand, instead of a walk to it: the one whose cast costs most
    /// (`BotPullApproach::PulledBefore`). The pull is kept while the caster of a grave cast stands beyond its range: the tank walks to that one.
    void PullStandOff(Player* tank, Run const& run, std::vector<StandUnit> const& units, BotTankOrders::StandStepState& state, uint32 now)
    {
        if (tank->IsNonMeleeSpellCast(false) || (state.PullFailedMs && getMSTimeDiff(state.PullFailedMs, now) < STAND_STEP_GAP_MS))
            return;
        // The boss of a carry gather is pulled next: its pack is pulled in beside him (`BotCarryOrders`).
        if (Creature const* const boss = run.Pull.WalkCarryBoss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkCarryBoss))
        {
            uint32 const inMs = InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss);
            if (BotCarryRules::KeepsPull(boss->IsAlive() && !boss->IsInCombat(), BossPullable(boss), inMs))
                return;
        }
        StandUnit const* pick = nullptr;
        BotPullApproach::FarCaster picked;
        uint32 spell = 0;
        bool graveBeyond = false;
        for (StandUnit const& u : units)
        {
            if (u.Kind != StandUnitKind::StandOff || u.Yd < STAND_CASTER_MIN_YD || IsEncounterBoss(u.C))
                continue;
            BotPullApproach::FarCaster const caster{ sBotRotationMgr->CasterCost(tank, u.C->GetGUID()), u.Yd };
            if (uint32 const ready = BotTankTools::ReadyPull(tank, u.C); !ready)
                graveBeyond = graveBeyond || (BotPullApproach::GraveCaster(caster.Cost) && u.Yd <= BotPullApproach::FAR_CASTER_YD);
            else if (!pick || BotPullApproach::PulledBefore(caster, picked))
            {
                pick = &u;
                picked = caster;
                spell = ready;
            }
        }
        if (!pick || (graveBeyond && !BotPullApproach::GraveCaster(picked.Cost)))
            return;
        BotAI::FaceForAction(tank, pick->C);
        SpellCastResult const result = tank->CastSpell(pick->C, spell, CastSpellExtraArgs());
        state.PullFailedMs = result == SPELL_CAST_OK ? 0 : (now ? now : 1);
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "pull_in" : "pull_in_failed")
            .UInt("chain", run.Chain.ChainId).UInt("entry", pick->C->GetEntry()).Real("creature_yd", pick->Yd).Real("cost", picked.Cost).UInt("spell", spell)
            .UInt("cast_result", uint32(result)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }
}

namespace BotPullApproachDetail
{
    void PullTrailing(Player* tank, Run& run, uint32 now)
    {
        if (!run.PullRoute.KeyLevel || !tank->IsInCombat() || tank->IsNonMeleeSpellCast(false)
            || (run.Pull.TrailPullMs && getMSTimeDiff(run.Pull.TrailPullMs, now) < STAND_STEP_GAP_MS))
            return;
        Creature* pick = nullptr;
        BotPullApproach::FarCaster picked;
        uint32 spell = 0;
        for (ObjectGuid const& guid : run.Pack)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || IsEncounterBoss(creature) || !BotWakeGate::FightsParty(creature, tank->GetGroup()))
                continue;
            float const yd = tank->GetExactDist2d(creature);
            BotPullApproach::FarCaster const caster{ sBotRotationMgr->CasterCost(tank, guid), yd };
            if ((pick && !BotPullApproach::PulledBefore(caster, picked)) || !BotPullApproach::PullsTrailing(creature->IsNonMeleeSpellCast(false), yd))
                continue;
            if (uint32 const ready = BotTankTools::ReadyPull(tank, creature))
            {
                pick = creature;
                picked = caster;
                spell = ready;
            }
        }
        if (!pick)
            return;
        run.Pull.TrailPullMs = now ? now : 1;
        BotAI::FaceForAction(tank, pick);
        SpellCastResult const result = tank->CastSpell(pick, spell, CastSpellExtraArgs());
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "pull_trailing" : "pull_trailing_failed")
            .UInt("chain", run.Chain.ChainId).UInt("entry", pick->GetEntry()).Real("creature_yd", picked.Yd).UInt("spell", spell)
            .UInt("cast_result", uint32(result)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }
}

bool BotPullApproachOrders::ReliefRun(BotInstanceController& controller, Player* tank, Run& run, BotTankOrders::StandStepState& state, uint32 now)
{
    auto const it = controller.TankState().Relief.find(tank->GetGUID());
    if (it == controller.TankState().Relief.end())
        return false;
    BotTankOrders::ReliefState& relief = it->second;
    auto const row = [&](char const* result, auto const& more)
    {
        BotEvent event = RunRow("pull", "stand", tank, run.Group, run.InstanceId);
        event.Str("result", result).UInt("chain", run.Chain.ChainId).Real("x", relief.Spot.GetPositionX()).Real("y", relief.Spot.GetPositionY())
            .Real("spot_yd", tank->GetExactDist2d(relief.Spot)).Real("ahead_pct", relief.AheadPct).Real("tank_hp_pct", tank->GetHealthPct());
        more(event);
        event.Emit();
    };
    // The next gather's walk and its waits have the tank's feet.
    if (BotTankRelief::Draws(run.Pull.WalkGather, run.Chain.ChainGathering, run.Pull.WalkCollapseMs != 0))
    {
        if (relief.Running)
            row("relief_cut", [&](BotEvent& event) { event.UInt("ms", getMSTimeDiff(relief.RunMs, now)).Str("why", "draws"); });
        relief.Running = false;
        relief.AskedMs = 0;
        return false;
    }
    if (relief.Running)
    {
        uint32 const ranMs = getMSTimeDiff(relief.RunMs, now);
        bool const there = tank->GetExactDist2d(relief.Spot) <= BotTankRelief::RUN_THERE_YD;
        bool const moves = tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
            && (tank->isMoving() || ranMs < STAND_STEP_START_MS);
        if (!there && moves && ranMs < BotTankRelief::RUN_MAX_MS)
        {
            // The members that wait for the fight go where it goes.
            run.Chain.PatrolSpot = relief.Spot;
            run.Chain.PatrolSpotMs = now ? now : 1;
            state.LaneMs = now ? now : 1;
            state.Gate = "relief";
            return true;
        }
        // Something else took its feet: the run goes on once they are free.
        if (!there && ranMs < BotTankRelief::RUN_MAX_MS && relief.Relaunches < BotTankRelief::RUN_RELAUNCHES && !tank->IsMovementPreventedByCasting()
            && BotAI::MayMoveBot(tank, MoveOwner::Stand, "relief_run")
            && StandLaunchStep(tank, relief.Spot.GetPositionX(), relief.Spot.GetPositionY(), relief.Spot.GetPositionZ(), tank->GetAbsoluteAngle(relief.Spot),
                std::max(tank->GetSpeed(MOVE_RUN), BotPaceOrders::FootSpeed(tank))))
        {
            ++relief.Relaunches;
            state.LaneMs = now ? now : 1;
            state.Gate = "relief";
            return true;
        }
        relief.Running = false;
        // The stand is here now: the lane's other steps stay near it.
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
        state.Stepping = false;
        row(there ? "relief_there" : "relief_cut", [&](BotEvent& event) { event.UInt("ms", ranMs); });
        return false;
    }
    if (!relief.AskedMs || getMSTimeDiff(relief.AskedMs, now) > 500 || tank->IsMovementPreventedByCasting()
        || (relief.NoneMs && getMSTimeDiff(relief.NoneMs, now) < 3000))
        return false;

    float px = 0.0f, py = 0.0f, spread = 0.0f;
    std::vector<StandUnit> const units = StandUnits(tank, run, state, now);
    if (!StandCentroid(units, [](StandUnit const& u) { return u.Yd <= STAND_HOLD_YD; }, px, py, spread))
        return false;
    Player* const healer = StandHealer(tank);
    std::vector<BotTankRelief::Point> ranged;
    for (GroupReference const& reference : tank->GetGroup()->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive() && member->GetMap() == tank->GetMap()
            && member->GetExactDist2d(px, py) > STAND_PACK_NEAR_YD)
            ranged.push_back({ member->GetPositionX(), member->GetPositionY() });
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin) && PatrolKeeps(tank, state, now, x, y, z, true);
    };
    BotTankRelief::Point const from{ tank->GetPositionX(), tank->GetPositionY() };
    StandRefusals refused;
    uint32 through = 0, woken = 0, ways = 0;
    for (BotTankRelief::Point const& end : BotTankRelief::RunEnds(from, { px, py }, healer ? BotTankRelief::Point{ healer->GetPositionX(), healer->GetPositionY() } : from))
    {
        if (BotTankRelief::ThroughMembers(from, end, ranged))
        {
            ++through;
            continue;
        }
        float z = 0.0f;
        if (!StandSpotSafe(tank, clear, healer, hazards, end.first, end.second, z, &refused, nullptr, STAND_HEALER_LAG_YD))
            continue;
        // Nothing that waits wakes on the way or from the fight at its end.
        Position spot;
        uint32 tested = 0;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        if (!ClearStandSpot(tank, run, { Position(end.first, end.second, z) }, spot, tested, blocker, blockerMargin, 0.0f, nullptr, 0.5f, nullptr, true))
        {
            ++woken;
            continue;
        }
        Movement::PointsArray way;
        float wayYd = 0.0f;
        if (BotSteer::WalkedPath(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), way))
            for (std::size_t i = 1; i < way.size(); ++i)
                wayYd += (way[i] - way[i - 1]).length();
        if (way.empty() || wayYd > 1.25f * tank->GetExactDist2d(spot))
        {
            ++ways;
            continue;
        }
        float const speed = std::max(tank->GetSpeed(MOVE_RUN), BotPaceOrders::FootSpeed(tank));
        if (!StandLaunchStep(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), tank->GetAbsoluteAngle(spot), speed))
            return false;
        relief.Spot = spot;
        relief.Running = true;
        relief.RunMs = now ? now : 1;
        relief.Relaunches = 0;
        relief.AskedMs = 0;
        state.PatrolMoves = false;
        state.Stepping = false;
        state.LaneMs = now ? now : 1;
        state.Gate = "relief";
        ++state.Steps;
        row("relief_run", [&](BotEvent& event) { event.Real("speed", speed).UInt("through", through).UInt("woken", woken); });
        return true;
    }
    relief.NoneMs = now ? now : 1;
    row("relief_none", [&](BotEvent& event)
    {
        event.UInt("through", through).UInt("woken", woken).UInt("ways", ways).UInt("ground", refused.Ground).UInt("hazard", refused.Hazard)
            .UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor);
    });
    return false;
}

bool BotPullApproachOrders::PatrolStep(BotInstanceController& controller, Player* tank, Run& run, BotTankOrders::StandStepState& state, uint32 now)
{
    if (!state.PatrolMs || getMSTimeDiff(state.PatrolMs, now) >= PATROL_READ_MS)
    {
        state.PatrolMs = now ? now : 1;
        Group const* const group = tank->GetGroup();
        double const leftSec = BotGatherCapacity::KillLeftSec(controller, run.Group, now);
        state.PatrolWatch = BotPatrolOrders::WatchOf(tank, tank->GetPosition(), [&](Creature const* creature)
            {
                return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || BotWakeGate::FightsParty(creature, group)
                    || std::find(run.Chain.ChainOrder.begin(), run.Chain.ChainOrder.end(), creature->GetGUID()) != run.Chain.ChainOrder.end();
            }, 0.0f, leftSec);
        float const untilSec = state.PatrolWatch.ToSec;
        state.PatrolWatch.ToSec = BotPatrolRules::LookEnd(state.PatrolWatch.FromSec, untilSec, KillsOnTheSpot(tank, run));
        Creature* patrol = nullptr;
        state.PatrolSec = BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), &patrol, true);
        // One comes within the stay: the tank goes to a place that is clear for the rest of the fight.
        if (state.PatrolSec >= 0.0f)
            state.PatrolWatch.ToSec = untilSec;
        bool const holds = state.PatrolMoves && BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, state.PatrolSpot.GetPositionX(),
            state.PatrolSpot.GetPositionY(), state.PatrolSpot.GetPositionZ(), nullptr, true) < 0.0f;
        if (state.PatrolSec < 0.0f)
            state.PatrolMoves = false;
        else if (!holds && (!state.PatrolNoneMs || getMSTimeDiff(state.PatrolNoneMs, now) >= PATROL_NONE_MS))
        {
            Position spot;
            Creature* blocker = nullptr;
            float blockerMargin = 0.0f;
            uint32 tested = 0;
            // The place the gather was planned at comes first, a nearer one after it: that one was found clear for the whole fight.
            bool const planned = (run.Chain.ChainGathering || run.Chain.ChainFighting) && run.Chain.FightChain && run.Chain.FightChain == run.Chain.ChainId
                && tank->GetExactDist2d(run.Chain.FightPos) <= STAND_MOVE_MAX_YD
                && ClearStandSpot(tank, run, { run.Chain.FightPos }, spot, tested, blocker, blockerMargin, 0.0f, &state.PatrolWatch, STAND_MOVE_STEP_YD, nullptr, true);
            state.PatrolMoves = planned || ClearStandSpot(tank, run, { tank->GetPosition() }, spot, tested, blocker, blockerMargin, STAND_MOVE_STEP_YD,
                &state.PatrolWatch, STAND_PATROL_MAX_YD, nullptr, true);
            std::optional<BotHoldOrders::Choice> hold;
            uint32 const needMs = uint32((state.PatrolWatch.ToSec - state.PatrolSec) * 1000.0f);
            uint32 const boundMs = std::max<uint32>(PATROL_NONE_MS, uint32(state.PatrolSec * 1000.0f));
            bool held = false;
            if (!state.PatrolMoves && patrol)
            {
                held = BotHoldOrders::StandOf(controller, run, patrol, 0) != BotHoldRules::Stand::Over;
                if (!held)
                    hold = BotHoldOrders::Choose(controller, run, patrol, needMs, boundMs, {}, now);
            }
            BotPatrolRules::FightAnswer const answer = BotPatrolRules::AnswerOf(state.PatrolSec, state.PatrolMoves, held || hold);
            if (state.PatrolMoves)
                state.PatrolSpot = spot;
            else
                state.PatrolNoneMs = now ? now : 1;
            if (hold)
                BotHoldOrders::Issue(controller, run, *hold, patrol, needMs, boundMs, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), "patrol", now);
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", answer == BotPatrolRules::FightAnswer::Moves ? "patrol_moves"
                : answer == BotPatrolRules::FightAnswer::Holds ? "patrol_held" : "patrol_taken").UInt("chain", run.Chain.ChainId)
                .UInt("entry", patrol ? patrol->GetEntry() : 0).UInt("spawn_id", patrol ? uint32(patrol->GetSpawnId()) : 0)
                .Real("patrol_yd", patrol ? tank->GetExactDist2d(patrol) : -1.0f).Real("patrol_sec", state.PatrolSec).Real("until_sec", state.PatrolWatch.ToSec)
                .Bool("planned", planned).Real("from_x", tank->GetPositionX()).Real("from_y", tank->GetPositionY())
                .Real("x", state.PatrolMoves ? spot.GetPositionX() : 0.0f).Real("y", state.PatrolMoves ? spot.GetPositionY() : 0.0f)
                .Real("spot_yd", state.PatrolMoves ? tank->GetExactDist2d(spot) : -1.0f).UInt("tested", tested)
                .UInt("spell", hold ? hold->Spell : 0).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        }
        else if (!holds)
            state.PatrolMoves = false;
    }
    if (!state.PatrolMoves)
        return false;
    run.Chain.PatrolSpot = state.PatrolSpot;
    run.Chain.PatrolSpotMs = now ? now : 1;
    if (tank->GetExactDist2d(state.PatrolSpot) <= PATROL_THERE_YD)
    {
        state.PatrolMoves = false;
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
        return false;
    }
    state.LaneMs = now ? now : 1;
    // A step in flight runs to its end, the lane's other steps too.
    if (state.Stepping && tank->isMoving() && getMSTimeDiff(state.StepMs, now) < STAND_STEP_MAX_MS
        && tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && tank->GetExactDist2d(state.StepSpot) > 0.75f)
    {
        state.Gate = "stepping";
        return true;
    }
    if (tank->IsMovementPreventedByCasting())
    {
        state.Gate = "patrol_busy";
        return true;
    }
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    std::vector<BotHazard::Hazard> const none;
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f, hereMargin = 0.0f;
        if (BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin))
            return true;
        BotWakeGate::ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), nearest, hereMargin);
        return margin >= hereMargin;
    };
    float const facing = tank->GetVictim() ? tank->GetAbsoluteAngle(tank->GetVictim()) : tank->GetOrientation();
    std::vector<BotPullApproach::Point> const steps = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
        { state.PatrolSpot.GetPositionX(), state.PatrolSpot.GetPositionY() }, STAND_STACK_STEP_YD);
    // Out of every hazard first; none: across the ground on the way while the tank is healthy.
    for (std::vector<BotHazard::Hazard> const* const minded : { &hazards, &none })
    {
        if (minded == &none && tank->GetHealthPct() < STAND_CROSS_HEALTH_PCT)
            break;
        for (BotPullApproach::Point const& end : steps)
        {
            float z = 0.0f;
            if (!StandSpotSafe(tank, clear, nullptr, *minded, end.first, end.second, z))
                continue;
            if (!StandLaunchStep(tank, end.first, end.second, z, facing, STAND_GROUND_SPEED))
                return false;
            state.Stepping = true;
            state.StepSpot.Relocate(end.first, end.second, z);
            state.StepMs = now ? now : 1;
            state.StepWhy = "patrol";
            state.Gate = "patrol";
            ++state.Steps;
            return true;
        }
    }
    state.Gate = "patrol_blocked";
    state.PatrolMoves = false;
    state.PatrolNoneMs = now ? now : 1;
    return false;
}

void BotPullApproachOrders::StandPackRow(BotInstanceController& controller, Player* tank, Run& run)
{
    if ((!run.Chain.StandAtMs && !run.Chain.ChainGathering) || run.Pack.empty())
        return;
    uint32 const now = getMSTime();
    BotTankOrders::StandStepState& state = controller.TankState().StandStep[tank->GetGUID()];
    if (state.ChainId != run.Chain.ChainId)
        state = BotTankOrders::StandStepState{ run.Chain.ChainId };
    // the gather's walk (negative seconds, from the chain's start) and the stand's first 60 s
    int32 const since = run.Chain.StandAtMs ? int32(getMSTimeDiff(run.Chain.StandAtMs, now)) : -int32(getMSTimeDiff(run.Chain.ChainStartMs, now));
    if (since > int32(STAND_LANE_MS) || (state.RowMs && getMSTimeDiff(state.RowMs, now) < STAND_PACK_ROW_MS))
        return;
    state.RowMs = now ? now : 1;
    std::vector<StandUnit> units = StandUnits(tank, run, state, now);
    if (units.empty())
        return;
    float cx = 0.0f, cy = 0.0f, spread = 0.0f;
    StandCentroid(units, [](StandUnit const& u) { return u.Kind != StandUnitKind::Immobile; }, cx, cy, spread);
    uint32 near = 0, onTank = 0;
    for (StandUnit const& u : units)
    {
        near += u.Yd <= STAND_PACK_NEAR_YD ? 1 : 0;
        onTank += u.C->GetVictim() == tank ? 1 : 0;
    }
    std::sort(units.begin(), units.end(), [](StandUnit const& a, StandUnit const& b) { return a.Yd > b.Yd; });
    std::ostringstream list;
    for (StandUnit const& u : units)
        list << (list.tellp() > 0 ? ";" : "") << u.C->GetEntry() << ":" << int32(u.C->GetPositionX() * 10.0f) / 10.0f << ":"
             << int32(u.C->GetPositionY() * 10.0f) / 10.0f << ":" << int32(u.C->GetHealthPct()) << ":" << StandKindChar(u.Kind);
    std::ostringstream far;
    std::size_t listed = 0;
    for (StandUnit const& u : units)
    {
        if (u.Yd <= STAND_PACK_NEAR_YD || listed >= STAND_PACK_FAR_LISTED)
            break;
        Unit const* const victim = u.C->GetVictim();
        Spell const* const casting = u.C->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        far << (listed ? ";" : "") << u.C->GetEntry() << ":" << int32(u.Yd) << ":" << (casting ? casting->GetSpellInfo()->Id : 0) << ":"
            << (!victim ? "none" : victim == tank ? "tank" : victim->GetName()) << ":"
            << (u.Kind == StandUnitKind::Held ? "held" : u.C->isMoving() ? "moving" : "still") << ":"
            << uint32(u.C->GetMotionMaster()->GetCurrentMovementGeneratorType()) << ":" << StandKindChar(u.Kind) << ":"
            << (u.C->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? u.C->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id : 0) << ":"
            << (u.C->CanNotReachTarget() ? 1 : 0);
        ++listed;
    }
    RunRow("pull", "stand_pack", tank, run.Group, run.InstanceId).UInt("chain", run.Chain.ChainId).Real("s", since / 1000.0)
        .UInt("fighting", uint32(units.size())).UInt("near", near).UInt("on_tank", onTank).Real("spread_yd", spread)
        .Real("far_yd", units.front().Yd).Bool("tank_moving", tank->isMoving()).Real("tank_hp_pct", tank->GetHealthPct())
        .Str("far", far.str()).Real("tank_x", tank->GetPositionX()).Real("tank_y", tank->GetPositionY())
        .Real("tank_o", tank->GetOrientation()).Bool("stand", run.Chain.StandAtMs != 0).Str("units", list.str())
        .Str("step", state.StepWhy).Str("anchor", state.Anchor.IsEmpty() ? "" : state.AnchorWhy)
        .Real("stack_x", state.Anchor.IsEmpty() ? 0.0f : state.StackPoint.GetPositionX())
        .Real("stack_y", state.Anchor.IsEmpty() ? 0.0f : state.StackPoint.GetPositionY())
        .Str("gate", state.Gate).Str("lane_src", state.LaneSrc).UInt("steps", state.Steps).UInt("cuts", state.Cuts)
        .UInt("ground_steps", state.GroundSteps).Bool("in_ground", [&]()
        {
            std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
            return std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
            {
                float hx = 0.0f, hy = 0.0f;
                BotHazard::GetCentre(hazard, hx, hy);
                return StandGround(hazard) && tank->GetExactDist2d(hx, hy) <= hazard.Radius + tank->GetCombatReach();
            });
        }())
        .Int("posture_age_ms", state.PostureMs ? int32(getMSTimeDiff(state.PostureMs, now)) : -1).Int("lane_age_ms", state.LaneMs ? int32(getMSTimeDiff(state.LaneMs, now)) : -1)
        .UInt("tank_cast", tank->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? tank->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id : 0)
        .UInt("tank_channel", tank->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? tank->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id : 0)
        .Bool("cast_holds", tank->IsMovementPreventedByCasting())
        .UInt("tank_motion", uint32(tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE))).Emit();
}

bool BotPullApproachOrders::PrisonStep(Player* tank, Run& run, BotTankOrders::StandStepState& state, uint32 now)
{
    // The step goes on to its end.
    if (state.Stepping && std::string_view(state.StepWhy) == "prison")
    {
        if (tank->GetExactDist2d(state.StepSpot) > 0.75f && getMSTimeDiff(state.StepMs, now) < PRISON_STEP_MAX_MS
            && tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            return true;
        state.Stepping = false;
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
    }
    Group const* const group = tank->GetGroup();
    if (!group || group->isRaidGroup() || !tank->IsInCombat() || tank->HasUnitState(UNIT_STATE_ROOT) || tank->IsMovementPreventedByCasting()
        || (state.PrisonMs && getMSTimeDiff(state.PrisonMs, now) < PRISON_READ_MS))
        return false;
    state.PrisonMs = now ? now : 1;
    std::vector<Player*> held;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != tank && member->IsInWorld() && member->GetMap() == tank->GetMap()
            && member->IsAlive() && Imprisoned(member))
            held.push_back(member);
    auto const struck = [&](Position const& at) { return std::ranges::any_of(held, [&](Player* member) { return StruckInPrison(tank, member, at); }); };
    if (held.empty() || !struck(tank->GetPosition()))
        return false;
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin);
    };
    for (float yd = PRISON_STEP_YD; yd <= PRISON_STEP_MAX_YD; yd += PRISON_STEP_YD)
        for (uint32 i = 0; i < PRISON_STEP_ANGLES; ++i)
        {
            float const angle = float(i) * 2.0f * float(M_PI) / float(PRISON_STEP_ANGLES);
            float const x = tank->GetPositionX() + yd * std::cos(angle), y = tank->GetPositionY() + yd * std::sin(angle);
            float z = 0.0f;
            if (struck(Position(x, y, tank->GetPositionZ())) || !StandSpotSafe(tank, clear, nullptr, hazards, x, y, z))
                continue;
            if (!StandLaunchStep(tank, x, y, z, tank->GetAbsoluteAngle(x, y), tank->GetSpeed(MOVE_RUN)))
                return false;
            state.Stepping = true;
            state.StepSpot.Relocate(x, y, z);
            state.StepMs = now ? now : 1;
            state.StepWhy = "prison";
            state.Gate = "prison";
            ++state.Steps;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "prison_moves").UInt("chain", run.Chain.ChainId).Real("step_yd", yd)
                .UInt("member", held.front()->GetGUID().GetCounter()).Real("member_yd", tank->GetExactDist2d(held.front())).Real("x", x).Real("y", y)
                .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
            return true;
        }
    return false;
}

bool BotPullApproachOrders::Stand(BotInstanceController& controller, Player* tank, Run& run, char const* source)
{
    // The stand's start is set only for a chain with a stand and cleared when the next chain begins; the chain's end (the
    // pack collapsed, the walk's order closed) clears the stand's kind but not the lane, which runs while the party fights
    // the gathered pack (`StandWindow`), and in any trash fight with an immobile kill-first creature (`AnchorFight`).
    if (!tank->IsAlive())
        return false;
    if (DrawsBoss(tank) || BotBossFloorOrders::GoesIn(tank))
    {
        if (auto const kept = controller.TankState().StandStep.find(tank->GetGUID()); kept != controller.TankState().StandStep.end())
            kept->second.Stepping = false;
        return false;
    }
    uint32 const now = getMSTime();
    uint32 const standMs = run.Chain.StandAtMs ? getMSTimeDiff(run.Chain.StandAtMs, now) : 0;
    bool const window = StandWindow(run, now);
    // Outside the window the lane has work only on a map whose guide names kill-first creatures.
    bool const patrols = PatrolLane(tank, run);
    if (auto const kept = controller.TankState().StandStep.find(tank->GetGUID()); kept != controller.TankState().StandStep.end() && kept->second.PatrolMoves
        && !BotPatrolRules::KeepsSpot(true, patrols, tank->GetExactDist2d(kept->second.PatrolSpot), STAND_MOVE_MAX_YD))
    {
        kept->second.PatrolMoves = false;
        kept->second.PatrolMs = 0;
        kept->second.Stepping = false;
        run.Chain.PatrolSpotMs = 0;
    }
    if (!window && !patrols && (!tank->IsInCombat() || controller.KillFirstEntries().empty()))
        return false;
    BotTankOrders::StandStepState& state = controller.TankState().StandStep[tank->GetGUID()];
    if (state.ChainId != run.Chain.ChainId)
        state = BotTankOrders::StandStepState{ run.Chain.ChainId };
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || tank->GetVehicle())
    {
        state.Gate = "tank_held";
        return false;
    }
    // The party's shelter from an instance hazard comes before the stack: the tank fights from its place there
    // (`BotTankOrders::TankHoldsSpot`) and the pack comes in to it.
    if (float x = 0.0f, y = 0.0f, z = 0.0f; BotShelterOrders::TankSpot(tank, x, y, z))
    {
        state.Gate = "shelter";
        state.Stepping = false;
        return false;
    }
    if (ReliefRun(controller, tank, run, state, now) || PrisonStep(tank, run, state, now))
        return true;
    if (patrols && PatrolStep(controller, tank, run, state, now))
        return true;
    std::vector<StandUnit> const units = StandUnits(tank, run, state, now);
    if (window)
        PullStandOff(tank, run, units, state, now);
    bool const left = !window && std::any_of(units.begin(), units.end(), [&](StandUnit const& u) { return LeftCaster(tank, run, u); });
    if (!window && !left && !AnchorFight(tank, run, units))
    {
        state.Gate = run.Chain.StandAtMs && !run.Chain.ChainGathering && !run.Chain.ChainFighting ? "chain_over" : "no_window";
        if (!state.Anchor.IsEmpty())
            state.AnchorRetryMs[state.Anchor] = now ? now : 1;
        state.Anchor = ObjectGuid::Empty;
        return false;
    }
    if (!state.OriginSet)
    {
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
    }
    state.LaneMs = now ? now : 1;
    state.LaneSrc = source;
    MotionMaster* const motion = tank->GetMotionMaster();

    // A lasting ground area the tank stands in, and whether a spot is in one.
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    auto const groundAt = [&](float x, float y)
    {
        return std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
        {
            if (!StandGround(hazard))
                return false;
            float hx = 0.0f, hy = 0.0f;
            BotHazard::GetCentre(hazard, hx, hy);
            return std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach();
        });
    };
    bool const inGround = groundAt(tank->GetPositionX(), tank->GetPositionY());

    // A step in flight runs to its end, unless the tank stands in ground and the step ends in it too.
    if (state.Stepping && inGround && groundAt(state.StepSpot.GetPositionX(), state.StepSpot.GetPositionY()))
        state.Stepping = false;
    if (state.Stepping)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        // A spline launched this tick starts moving at the motion master's next update.
        if (active == POINT_MOTION_TYPE && (tank->isMoving() || getMSTimeDiff(state.StepMs, now) < STAND_STEP_START_MS)
            && getMSTimeDiff(state.StepMs, now) < STAND_STEP_MAX_MS)
        {
            state.Gate = "stepping";
            return true;
        }
        state.Stepping = false;
        // A step another mover replaced before it reached its spot.
        if (float const left = tank->GetExactDist2d(state.StepSpot); left > 0.75f)
        {
            ++state.Cuts;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "step_cut").UInt("chain", run.Chain.ChainId)
                .UInt("motion", uint32(active)).Bool("moving", tank->isMoving()).Real("left_yd", left)
                .UInt("ms", getMSTimeDiff(state.StepMs, now)).Str("kind", state.StepWhy).Real("seconds", standMs / 1000.0).Emit();
        }
    }

    auto const row = [&](char const* result, Creature const* creature, float x, float y)
    {
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", result).UInt("chain", run.Chain.ChainId)
            .UInt("entry", creature ? creature->GetEntry() : 0).Real("creature_yd", creature ? tank->GetExactDist2d(creature) : 0.0f)
            .Real("x", x).Real("y", y).Real("origin_yd", tank->GetExactDist2d(state.Origin)).UInt("steps", state.Steps)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
    };

    // The stack point: an immobile creature within reach (`AnchorRetryMs`), else a caster standing off (each picked once).
    Creature* anchor = state.Anchor.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, state.Anchor);
    if (anchor && (!anchor->IsAlive()
        || (getMSTimeDiff(state.AnchorMs, now) >= STAND_ANCHOR_MAX_MS && !(state.AnchorArrived && std::string_view(state.AnchorWhy) == "immobile"))
        || (std::string_view(state.AnchorWhy) == "caster" && tank->GetExactDist2d(anchor) <= STAND_CASTER_REACH_YD)))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        if (std::string_view(state.AnchorWhy) == "immobile")
            state.AnchorRetryMs[anchor->GetGUID()] = std::max<uint32>(1, now + STAND_ANCHOR_RETRY_MS);
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    // An immobile creature that comes into reach goes before a caster: that one walks to the tank by itself.
    if (anchor && std::string_view(state.AnchorWhy) == "caster" && std::any_of(units.begin(), units.end(), [&](StandUnit const& u)
        { return u.Kind == StandUnitKind::Immobile && u.Yd <= STAND_ANCHOR_YD && AnchorOpen(state, u.C->GetGUID(), now); }))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    // So does a caster of a grave cast that stands off farther than the tank walks to another: it is left out of every member's reach.
    auto const walkedTo = [&](StandUnit const& u)
    {
        return BotPullApproach::FarCaster{ sBotRotationMgr->CasterCost(tank, u.C->GetGUID()), u.Yd };
    };
    // The boss a pack was carried to is not dragged to that pack's casters, but for one that would kill from out of reach (`LeftCaster`).
    Creature const* const carryBoss = run.Carry.Boss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Carry.Boss);
    bool const bossFights = carryBoss && carryBoss->IsAlive() && BotWakeGate::FightsParty(carryBoss, tank->GetGroup());
    auto const opensCaster = [&](StandUnit const& u)
    {
        return u.Kind == StandUnitKind::StandOff && (!bossFights || LeftCaster(tank, run, u)) && u.Yd >= STAND_CASTER_MIN_YD && u.Yd <= BotPullApproach::CasterWalkYd(walkedTo(u).Cost, STAND_CASTER_MAX_YD)
            && u.C->GetVictim() == tank && AnchorOpen(state, u.C->GetGUID(), now) && tank->IsWithinLOSInMap(u.C);
    };
    if (anchor && window && std::string_view(state.AnchorWhy) == "caster" && !BotPullApproach::GraveCaster(sBotRotationMgr->CasterCost(tank, anchor->GetGUID()))
        && std::any_of(units.begin(), units.end(), [&](StandUnit const& u) { return u.C != anchor && BotPullApproach::GraveCaster(walkedTo(u).Cost) && opensCaster(u); }))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    if (!anchor)
    {
        Creature* pick = nullptr;
        BotPullApproach::FarCaster picked;
        char const* why = "";
        // The creature whose death ends the hazard before every other: it is struck from inside its own area alone.
        ObjectGuid const ender = BotShelterOrders::EnderOf(tank->GetMap());
        for (StandUnit const& u : units)
            if (u.Kind == StandUnitKind::Immobile && u.Yd <= STAND_ANCHOR_YD && AnchorOpen(state, u.C->GetGUID(), now)
                && (!pick || (pick->GetGUID() != ender && (u.C->GetGUID() == ender || u.Yd < tank->GetExactDist2d(pick)))))
            {
                pick = u.C;
                why = "immobile";
            }
        auto const waitsForEscort = [&](ObjectGuid caster)
        {
            auto const still = state.StillSince.find(caster);
            return (still == state.StillSince.end() || getMSTimeDiff(still->second, now) < STAND_CASTER_ESCORTED_MS)
                && controller.TargetLane().HasOpen(caster, BotOrder::TargetRole::Escort);
        };
        if (!pick && (window || left))
            for (StandUnit const& u : units)
                if (opensCaster(u) && !waitsForEscort(u.C->GetGUID()) && (!pick || BotPullApproach::WalkedToBefore(walkedTo(u), picked)))
                {
                    pick = u.C;
                    picked = walkedTo(u);
                    why = "caster";
                }
        if (pick)
        {
            anchor = pick;
            state.Anchor = pick->GetGUID();
            state.AnchorWhy = why;
            state.AnchorMs = now ? now : 1;
            state.AnchorRetryMs[pick->GetGUID()] = 0;
            state.StackNoneMs = 0;
            state.AnchorArrived = false;
            float const reach = std::string_view(why) == "immobile" ? STAND_ANCHOR_REACH_YD : STAND_CASTER_REACH_YD;
            float const toTank = pick->GetAbsoluteAngle(tank);
            state.StackPoint.Relocate(pick->GetPositionX() + std::cos(toTank) * reach, pick->GetPositionY() + std::sin(toTank) * reach,
                pick->GetPositionZ());
            row(std::string_view(why) == "immobile" ? "stack_immobile" : "stack_caster", pick, state.StackPoint.GetPositionX(),
                state.StackPoint.GetPositionY());
        }
    }

    // A second immobile creature the stack point leaves out: the tank holds between the two (asked once per pair).
    if (anchor && std::string_view(state.AnchorWhy) == "immobile")
        for (StandUnit const& u : units)
            if (u.Kind == StandUnitKind::Immobile && u.C != anchor && !u.C->IsTotem() && anchor->GetExactDist2d(u.C) <= 2.0f * STAND_BETWEEN_YD
                && state.StackPoint.GetExactDist2d(u.C) > STAND_PACK_NEAR_YD && state.Between.insert({ anchor->GetGUID(), u.C->GetGUID() }).second)
            {
                state.StackPoint.Relocate((anchor->GetPositionX() + u.C->GetPositionX()) / 2.0f, (anchor->GetPositionY() + u.C->GetPositionY()) / 2.0f,
                    anchor->GetPositionZ());
                state.AnchorArrived = false;
                row("stack_between", u.C, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
                break;
            }

    // The pack the tank faces: the coming and held creatures within the hold reach (the stack point's creature when none).
    float cx = 0.0f, cy = 0.0f, spread = 0.0f;
    bool const pack = StandCentroid(units, [](StandUnit const& u)
        { return (u.Kind == StandUnitKind::Coming || u.Kind == StandUnitKind::Held) && u.Yd <= STAND_HOLD_YD; }, cx, cy, spread);
    bool const owns = (pack && window) || anchor;
    // Outside the window the combat hazard escape takes the tank out of ground.
    if (inGround && !window)
    {
        state.Gate = "ground_escape";
        return false;
    }
    if (inGround)
    {
        // Out of the ground to the spot nearest the stack point (the stand's origin when none), the pack kept in front.
        float const facing = pack && std::hypot(cx - tank->GetPositionX(), cy - tank->GetPositionY()) > 0.5f
            ? tank->GetAbsoluteAngle(cx, cy) : anchor ? tank->GetAbsoluteAngle(anchor)
            : tank->GetVictim() ? tank->GetAbsoluteAngle(tank->GetVictim()) : tank->GetOrientation();
        Position const& goal = anchor ? state.StackPoint : state.Origin;
        Player* const healer = StandHealer(tank);
        Creature* hereNearest = nullptr;
        float hereMargin = 0.0f;
        bool const hereClear = BotWakeGate::ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
            hereNearest, hereMargin);
        auto const clear = [&](float x, float y, float z)
        {
            Creature* nearest = nullptr;
            float margin = 0.0f;
            return (BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin))
                && PatrolKeeps(tank, state, now, x, y, z, true);
        };
        // On its way to an immobile creature it goes on through the ground: the nearest way out is the way it came, and it would walk into the
        // same area again.
        if (anchor && !state.AnchorArrived && std::string_view(state.AnchorWhy) == "immobile" && tank->GetHealthPct() >= STAND_CROSS_HEALTH_PCT)
        {
            std::vector<BotHazard::Hazard> const none;
            float const leftYd = tank->GetExactDist2d(state.StackPoint), toStack = tank->GetAbsoluteAngle(state.StackPoint);
            auto const dry = [&](float x, float y)
            {
                return std::none_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
                {
                    float hx = 0.0f, hy = 0.0f;
                    BotHazard::GetCentre(hazard, hx, hy);
                    return StandGround(hazard) && std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() + 0.5f;
                });
            };
            for (float const stepYd : STAND_CROSS_STEPS_YD)
            {
                float const yd = std::min(stepYd, leftYd);
                float const x = tank->GetPositionX() + std::cos(toStack) * yd, y = tank->GetPositionY() + std::sin(toStack) * yd;
                float z = 0.0f;
                if (dry(x, y) && StandSpotSafe(tank, clear, healer, none, x, y, z, nullptr, nullptr, STAND_HEALER_LAG_YD)
                    && StandLaunchStep(tank, x, y, z, facing, std::max(STAND_GROUND_SPEED, BotPaceOrders::FootSpeed(tank))))
                {
                    state.Stepping = true;
                    state.StepSpot.Relocate(x, y, z);
                    state.StepMs = now ? now : 1;
                    state.StepWhy = "ground_on";
                    state.Gate = "ground_on";
                    ++state.Steps;
                    RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_on").UInt("chain", run.Chain.ChainId)
                        .Real("x", x).Real("y", y).Real("step_yd", yd).Real("goal_yd", state.StackPoint.GetExactDist2d(x, y))
                        .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
                    return true;
                }
                if (stepYd >= leftYd)
                    break;
            }
        }
        StandRefusals refused;
        float best = -std::numeric_limits<float>::max();
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        for (float const ring : STAND_GROUND_RINGS_YD)
            for (uint32 k = 0; k < 16; ++k)
            {
                float const angle = float(k) * float(M_PI) / 8.0f;
                float const dx = std::cos(angle), dy = std::sin(angle);
                float const x = tank->GetPositionX() + dx * ring;
                float const y = tank->GetPositionY() + dy * ring;
                // The pack stays in front: a step through it costs as much as its length again.
                float const through = pack ? std::max(0.0f, dx * std::cos(facing) + dy * std::sin(facing)) * ring : 0.0f;
                float const score = -ring - 0.5f * goal.GetExactDist2d(x, y) - through;
                if (score <= best)
                    continue;
                float z = 0.0f;
                if (!StandSpotSafe(tank, clear, healer, hazards, x, y, z, &refused))
                    continue;
                best = score;
                tx = x, ty = y, tz = z;
            }
        // No spot out of every area: the spot in the fewest of them, fewer than here.
        if (best == -std::numeric_limits<float>::max())
        {
            auto const groundCount = [&](float x, float y)
            {
                uint32 n = 0;
                for (BotHazard::Hazard const& hazard : hazards)
                {
                    if (!StandGround(hazard))
                        continue;
                    float hx = 0.0f, hy = 0.0f;
                    BotHazard::GetCentre(hazard, hx, hy);
                    n += std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() ? 1 : 0;
                }
                return n;
            };
            uint32 const here = groundCount(tank->GetPositionX(), tank->GetPositionY());
            std::vector<BotHazard::Hazard> const none;
            for (float const ring : STAND_GROUND_RINGS_YD)
                for (uint32 k = 0; k < 16; ++k)
                {
                    float const angle = float(k) * float(M_PI) / 8.0f;
                    float const x = tank->GetPositionX() + std::cos(angle) * ring;
                    float const y = tank->GetPositionY() + std::sin(angle) * ring;
                    uint32 const there = groundCount(x, y);
                    float const score = -10.0f * float(there) - ring - 0.5f * goal.GetExactDist2d(x, y);
                    if (there >= here || score <= best)
                        continue;
                    float z = 0.0f;
                    if (!StandSpotSafe(tank, clear, healer, none, x, y, z))
                        continue;
                    best = score;
                    tx = x, ty = y, tz = z;
                }
        }
        bool const found = best > -std::numeric_limits<float>::max();
        // A backpedal at its pace; a side or forward step at the run's.
        float const along = std::cos(tank->GetAbsoluteAngle(tx, ty) - facing);
        float const speed = along < -0.7f ? STAND_GROUND_SPEED : std::max(STAND_GROUND_SPEED, BotPaceOrders::FootSpeed(tank));
        if (found && StandLaunchStep(tank, tx, ty, tz, facing, speed))
        {
            state.Stepping = true;
            state.StepSpot.Relocate(tx, ty, tz);
            state.StepMs = now ? now : 1;
            state.StepWhy = "ground";
            state.Gate = "ground";
            ++state.Steps;
            ++state.GroundSteps;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_step").UInt("chain", run.Chain.ChainId)
                .Real("x", tx).Real("y", ty).Real("step_yd", tank->GetExactDist2d(tx, ty)).Real("goal_yd", goal.GetExactDist2d(tx, ty))
                .Bool("anchor", anchor != nullptr).Bool("pack", pack).Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
            return true;
        }
        state.Gate = found ? "ground_refused" : "ground_none";
        if (!state.GroundNoneMs || getMSTimeDiff(state.GroundNoneMs, now) >= STAND_STEP_GAP_MS)
        {
            state.GroundNoneMs = now ? now : 1;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", state.Gate).UInt("chain", run.Chain.ChainId)
                .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
                .Real("seconds", standMs / 1000.0).Emit();
        }
        return true;
    }
    if (!owns)
    {
        state.StepWhy = "";
        state.Gate = "no_pack";
        return false;
    }
    float const facing = pack && std::hypot(cx - tank->GetPositionX(), cy - tank->GetPositionY()) > 0.5f
        ? tank->GetAbsoluteAngle(cx, cy) : anchor ? tank->GetAbsoluteAngle(anchor) : tank->GetOrientation();
    // A cast the step would cut (a channel such as Spinning Crane Kick walks on).
    bool const busy = tank->IsMovementPreventedByCasting();
    Player* const healer = StandHealer(tank);
    // Clear of every creature not fighting the party; where the tank already stands inside one's margin, a spot no nearer it.
    Creature* hereNearest = nullptr;
    float hereMargin = 0.0f;
    bool const hereClear = BotWakeGate::ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
        hereNearest, hereMargin);
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return (BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin))
            && PatrolKeeps(tank, state, now, x, y, z, false);
    };

    // The summoner the damage dealers strike first, standing in its own cast beside the tank.
    Creature const* castingSummoner = nullptr;
    for (StandUnit const& u : units)
        if (u.C->HasUnitState(UNIT_STATE_CASTING) && BotPullApproachOrders::SummonsKillFirst(u.C) && tank->IsWithinMeleeRange(u.C))
            castingSummoner = u.C;
    auto const leavesSummoner = [&](float x, float y)
    {
        return castingSummoner && BotPullChainRules::StepLeavesSummoner(castingSummoner->GetExactDist2d(tank),
            castingSummoner->GetExactDist2d(x, y), tank->GetMeleeRange(castingSummoner));
    };

    // The walk to the stack point.
    if (anchor && tank->GetExactDist2d(state.StackPoint) <= 1.0f)
        state.AnchorArrived = true;
    if (anchor && tank->GetExactDist2d(state.StackPoint) > (state.AnchorArrived ? STAND_ANCHOR_DRIFT_YD + 1.0f : 1.0f))
    {
        if (busy || (state.StepMs && getMSTimeDiff(state.StepMs, now) < STAND_STEP_GAP_MS / 2))
        {
            state.Gate = busy ? "stack_busy" : "stack_gap";
            return true;
        }
        // It goes on once the summoner walks again, which then follows the tank to the stack point.
        std::vector<BotPullApproach::Point> const first = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
            { state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY() }, STAND_STACK_STEP_YD);
        if (!first.empty() && leavesSummoner(first.front().first, first.front().second))
        {
            state.Gate = "summoner_casts";
            return true;
        }
        // The healer follows the stack: a step is refused for its reach only where it cannot see the tank now.
        Player const* const stepHealer = healer && healer->GetExactDist2d(tank) <= STAND_HEALER_YD && healer->IsWithinLOSInMap(tank)
            ? nullptr : healer;
        StandRefusals refused;
        bool const immobile = std::string_view(state.AnchorWhy) == "immobile";
        float const lagYd = immobile ? STAND_HEALER_LAG_YD : 0.5f;
        float z = 0.0f;
        bool spotSafe = StandSpotSafe(tank, clear, stepHealer, hazards, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY(), z,
            &refused, immobile ? anchor : nullptr, lagYd);
        if (!spotSafe && immobile)
            for (BotPullApproach::Point const& spot : BotPullApproach::StackSpots({ tank->GetPositionX(), tank->GetPositionY() },
                { anchor->GetPositionX(), anchor->GetPositionY() }, { std::begin(STAND_STACK_REACHES_YD), std::end(STAND_STACK_REACHES_YD) }))
                if (StandSpotSafe(tank, clear, stepHealer, hazards, spot.first, spot.second, z, &refused, anchor, lagYd))
                {
                    state.StackPoint.Relocate(spot.first, spot.second, z);
                    row("stack_spot", anchor, spot.first, spot.second);
                    spotSafe = true;
                    break;
                }
        auto const launch = [&](BotPullApproach::Point const& end, float endZ, char const* why)
        {
            if (!StandLaunchStep(tank, end.first, end.second, endZ, facing, STAND_STACK_SPEED))
                return false;
            state.Stepping = true;
            state.StepSpot.Relocate(end.first, end.second, endZ);
            state.StepMs = now ? now : 1;
            state.StepWhy = why;
            state.Gate = why;
            state.StackNoneMs = 0;
            state.StackShut.erase(anchor->GetGUID());
            ++state.Steps;
            return true;
        };
        if (spotSafe || !immobile)
        {
            std::vector<BotPullApproach::Point> const steps = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
                { state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY() }, STAND_STACK_STEP_YD);
            for (BotPullApproach::Point const& end : steps)
                if (StandSpotSafe(tank, clear, stepHealer, hazards, end.first, end.second, z, &refused, nullptr, lagYd))
                {
                    if (launch(end, z, "stack"))
                        return true;
                    break;
                }
            // Across the ground on the way, to a spot out of it.
            std::vector<BotHazard::Hazard> const none;
            if (window && spotSafe && !steps.empty() && tank->GetHealthPct() >= STAND_CROSS_HEALTH_PCT
                && StandSpotSafe(tank, clear, stepHealer, none, steps.front().first, steps.front().second, z, nullptr, nullptr, lagYd)
                && launch(steps.front(), z, "stack_cross"))
                return true;
        }
        if (!state.StackNoneMs || getMSTimeDiff(state.StackNoneMs, now) >= STAND_STEP_GAP_MS)
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "stack_blocked").UInt("chain", run.Chain.ChainId)
                .UInt("entry", anchor->GetEntry()).Real("creature_yd", tank->GetExactDist2d(anchor)).Bool("spot_safe", spotSafe)
                .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
                .Bool("window", window).Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
        state.StackNoneMs = now ? now : 1;
        if (immobile)
        {
            state.AnchorRetryMs[anchor->GetGUID()] = std::max<uint32>(1, now + STAND_STEP_GAP_MS);
            state.StackShut.insert(anchor->GetGUID());
        }
        state.Anchor = ObjectGuid::Empty;
        anchor = nullptr;
        if (!window)
        {
            state.Gate = "stack_blocked";
            return false;
        }
    }

    // Compaction: short side or back steps while a coming creature is still away or the pack is loose.
    bool loose = false;
    float sx = 0.0f, sy = 0.0f;
    uint32 stragglers = 0;
    float comingX = 0.0f, comingY = 0.0f, comingSpread = 0.0f;
    bool const coming = StandCentroid(units, [](StandUnit const& u) { return u.Kind == StandUnitKind::Coming; }, comingX, comingY, comingSpread);
    for (StandUnit const& u : units)
        if (u.Kind == StandUnitKind::Coming && BotPullChainRules::Straggles(u.Yd, u.C->IsWithinMeleeRange(tank)))
        {
            sx += u.C->GetPositionX();
            sy += u.C->GetPositionY();
            ++stragglers;
        }
    loose = coming && (stragglers || comingSpread > STAND_COMPACT_SPREAD_YD);
    // At an immobile creature's stack point the steps stay within `STAND_ANCHOR_DRIFT_YD` of it, so the pack stays on it.
    bool const atAnchor = anchor && std::string_view(state.AnchorWhy) == "immobile";
    Position const& centre = atAnchor ? state.StackPoint : state.Origin;
    float const driftYd = atAnchor ? STAND_ANCHOR_DRIFT_YD : STAND_DRIFT_YD;
    uint32 comers = 0, far = 0;
    for (StandUnit const& u : units)
        if (u.Kind == StandUnitKind::Coming)
        {
            ++comers;
            far += u.Yd > BotPullChainRules::STRAGGLER_YD ? 1 : 0;
        }
    bool const walksUp = !atAnchor && BotPullChainRules::PackWalksUp(far, comers);
    state.Gate = !loose ? (coming ? "tight" : "no_coming") : walksUp ? "walks_up" : anchor && !atAnchor ? "caster_anchor"
        : !atAnchor && standMs > STAND_COMPACT_MS ? "late" : busy ? "busy"
        : state.StepMs && getMSTimeDiff(state.StepMs, now) < STAND_STEP_GAP_MS ? "gap" : "";
    if (loose && !walksUp && (!anchor || atAnchor) && (atAnchor || standMs <= STAND_COMPACT_MS) && !busy
        && (!state.StepMs || getMSTimeDiff(state.StepMs, now) >= STAND_STEP_GAP_MS))
    {
        // Back from the pack (the coming creatures then close from the front), and sideways away from the stragglers' side
        // so they walk in past the front; the step stays near where the stand began.
        float bx = tank->GetPositionX() - comingX, by = tank->GetPositionY() - comingY;
        if (float const len = std::hypot(bx, by); len > 0.5f)
            bx /= len, by /= len;
        else
            bx = -std::cos(tank->GetOrientation()), by = -std::sin(tank->GetOrientation());
        float ax = 0.0f, ay = 0.0f;
        if (stragglers)
        {
            ax = tank->GetPositionX() - sx / float(stragglers);
            ay = tank->GetPositionY() - sy / float(stragglers);
            if (float const len = std::hypot(ax, ay); len > 0.5f)
                ax /= len, ay /= len;
            else
                ax = ay = 0.0f;
        }
        StandRefusals refused;
        float best = -std::numeric_limits<float>::max();
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        for (uint32 k = 0; k < 16; ++k)
        {
            float const angle = float(k) * float(M_PI) / 8.0f;
            float const dx = std::cos(angle), dy = std::sin(angle);
            float const x = tank->GetPositionX() + dx * STAND_STEP_YD;
            float const y = tank->GetPositionY() + dy * STAND_STEP_YD;
            float const drift = centre.GetExactDist2d(x, y);
            if (drift > driftYd && drift >= centre.GetExactDist2d(tank) - 0.5f)
            {
                ++refused.Drift;
                continue;
            }
            if (leavesSummoner(x, y))
                continue;
            float const score = (dx * bx + dy * by) + (dx * ax + dy * ay) - (atAnchor ? 0.3f : 0.05f) * drift;
            if (score <= best)
                continue;
            float z = 0.0f;
            if (!StandSpotSafe(tank, clear, healer, hazards, x, y, z, &refused))
                continue;
            best = score;
            tx = x, ty = y, tz = z;
        }
        if (best > -std::numeric_limits<float>::max() && StandLaunchStep(tank, tx, ty, tz, facing, STAND_STEP_SPEED))
        {
            state.Stepping = true;
            state.StepSpot.Relocate(tx, ty, tz);
            state.StepMs = now ? now : 1;
            state.StepWhy = "compact";
            state.Gate = "compact";
            ++state.Steps;
            return true;
        }
        state.StepMs = now ? now : 1;
        state.Gate = best > -std::numeric_limits<float>::max() ? "launch_refused" : "compact_none";
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "compact_none").UInt("chain", run.Chain.ChainId)
            .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
            .UInt("drift", refused.Drift).Real("healer_yd", healer ? healer->GetExactDist2d(tank) : -1.0f).Bool("here_clear", hereClear)
            .Real("origin_yd", tank->GetExactDist2d(state.Origin)).Real("seconds", standMs / 1000.0).Emit();
    }

    // Hold: stand facing the pack, the victim inside the swing arc.
    if (!tank->isMoving() || motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if ((active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE) && BotAI::MayMoveBot(tank, MoveOwner::Run, "stand_hold"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
    }
    state.StepWhy = loose ? "loose" : "hold";
    if (!tank->isMoving() && !busy && !FaceStandPack(tank, run.Pull.WalkCollapseTurns))
        if (Unit* const victim = tank->GetVictim(); victim && !tank->HasInArc(float(M_PI) / 2.0f, victim))
            BotAI::FaceForAction(tank, victim);
    return true;
}

namespace
{
    /// Whether \a info roots its target and has a creature summoned on it for as long as the aura lasts.
    bool Imprisons(SpellInfo const* info)
    {
        bool roots = false;
        bool summons = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            roots |= effect.ApplyAuraName == SPELL_AURA_MOD_ROOT || effect.ApplyAuraName == SPELL_AURA_MOD_ROOT_2;
            summons |= effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON;
        }
        return roots && summons;
    }

    bool SameName(SpellInfo const* a, SpellInfo const* b)
    {
        LocaleConstant const locale = sWorld->GetDefaultDbcLocale();
        char const* const nameA = a->SpellName ? a->SpellName->Str[locale] : nullptr;
        char const* const nameB = b->SpellName ? b->SpellName->Str[locale] : nullptr;
        return a == b || (nameA && nameB && *nameA && std::string_view(nameA) == nameB);
    }

    /// The spells of one mechanic lie within this many ids of each other and share its name.
    constexpr uint32 JAIL_SPELL_IDS = 10;

    /// Whether \a spell summons a kill-first creature of the guide of \a mapId.
    bool SpellSummonsKillFirst(uint32 mapId, uint32 spell)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        return info && std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [mapId](SpellEffectInfo const& effect)
            {
                return effect.IsEffect(SPELL_EFFECT_SUMMON) && effect.MiscValue > 0 && BotInstanceController::IsKillFirst(mapId, uint32(effect.MiscValue));
            });
    }

    /// What `SummonsKillFirst` and `FirstSummonSec` read of a creature entry once.
    struct Summoner
    {
        bool Summons = false;
        float FirstSec = 0.0f;
    };

    Summoner SummonerOf(Creature const* creature)
    {
        static std::mutex lock;
        static std::unordered_map<uint64, Summoner> byEntry;
        uint64 const key = (uint64(creature->GetMapId()) << 32) | creature->GetEntry();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const found = byEntry.find(key); found != byEntry.end())
                return found->second;
        }
        auto const summonsKillFirst = [creature](uint32 spell) { return SpellSummonsKillFirst(creature->GetMapId(), spell); };
        Summoner out;
        for (uint32 const spell : creature->m_spells)
            if (spell && summonsKillFirst(spell))
                out.Summons = true;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell && summonsKillFirst(holder.action.cast.spell))
            {
                out.Summons = true;
                if (float const sec = holder.GetEventType() == SMART_EVENT_UPDATE_IC ? float(holder.event.minMaxRepeat.min) / 1000.0f : 0.0f;
                    sec > 0.0f && (out.FirstSec <= 0.0f || sec < out.FirstSec))
                    out.FirstSec = sec;
            }
        std::lock_guard<std::mutex> guard(lock);
        byEntry[key] = out;
        return out;
    }
}

/// Whether \a creature summons a kill-first creature of the guide that stands where it is summoned (a SmartAI cast or a
/// creature spell with a summon effect of such an entry, such as Spirit of Hunger's Starvation Effigy). Read once per entry.
bool BotPullApproachOrders::SummonsKillFirst(Creature const* creature)
{
    return SummonerOf(creature).Summons;
}

float BotPullApproachOrders::FirstSummonSec(Creature const* creature)
{
    return SummonerOf(creature).FirstSec;
}

int32 BotPullApproachOrders::NextSummonMs(Creature const* creature)
{
    if (Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && SpellSummonsKillFirst(creature->GetMapId(), spell->GetSpellInfo()->Id))
        return 0;
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(creature->AI());
    if (!ai)
        return -1;
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST && holder.action.cast.spell
            && SpellSummonsKillFirst(creature->GetMapId(), holder.action.cast.spell))
            if (int32 const ms = int32(holder.timer); next < 0 || ms < next)
                next = ms;
    return next;
}

bool BotPullApproachOrders::StackHolds(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID())
        return false;
    auto const& steps = entry.Controller()->TankState().StandStep;
    auto const it = steps.find(tank->GetGUID());
    return it != steps.end() && !it->second.Anchor.IsEmpty() && std::string_view(it->second.AnchorWhy) == "immobile"
        && it->second.LaneMs && getMSTimeDiff(it->second.LaneMs, getMSTime()) < STAND_LANE_LIVE_MS;
}

bool BotPullApproachOrders::TaggerStops(Player* tagger, Run& run, Creature const* next)
{
    // Once the puller walks its pack back (or the stand began) the tagger takes no further pack it cannot bring to the stand
    // shortly after the puller (the reference taggers are at the stand when the pack lands); the creatures it did not tag wait.
    bool const walked = next && run.Chain.TagTarget == next->GetGUID();
    if (!run.Chain.StandAtMs && !(run.Pull.WalkRegroup && next && !walked))
        return false;
    if (Player const* const puller = ObjectAccessor::GetPlayer(*tagger, run.Tank); puller && next)
        if (SpellInfo const* const shot = BotPullChainOrders::RangedTag(tagger))
        {
            float const range = BotPullChainRules::TagRange(shot->GetMaxRange(false, tagger));
            // A tag it is about to cast is cast, also the next one that stands beside the last: its creature is not left out of the gather for
            // the last steps of the walk to it.
            if (BotPullChainRules::TagLands(std::max(0.0f, tagger->GetExactDist2d(next) - range), BotPaceOrders::FootSpeed(tagger)))
                return false;
            if (BotPullChainRules::TagsLate(std::max(0.0f, tagger->GetExactDist2d(next) - range), next->GetExactDist2d(run.Chain.StandPos),
                BotPaceOrders::FootSpeed(tagger), run.Chain.StandAtMs ? 0.0f : puller->GetExactDist2d(run.Chain.StandPos), BotPaceOrders::FootSpeed(puller)))
                return false;
        }
    Group const* const group = tagger->GetGroup();
    uint32 left = 0;
    for (ObjectGuid const& guid : run.Chain.Tags)
        if (Creature* const creature = ObjectAccessor::GetCreature(*tagger, guid); creature && creature->IsAlive()
            && !BotWakeGate::FightsParty(creature, group))
        {
            run.Chain.ChainSkipped.insert(guid);
            ++left;
        }
    Player* const tank = ObjectAccessor::GetPlayer(*tagger, run.Tank);
    uint32 const now = getMSTime();
    RunRow("pull", "chain", tagger, run.Group, run.InstanceId).Str("result", "tag_late").UInt("chain", run.Chain.ChainId)
        .UInt("creatures", left).Real("tank_yd", tank ? tagger->GetExactDist2d(tank) : -1.0f).Bool("stand", run.Chain.StandAtMs != 0)
        .Real("stand_s", run.Chain.StandAtMs ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : -1.0)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
    run.Chain.Tags.clear();
    run.Chain.TagTarget = ObjectGuid::Empty;
    if (tagger->isMoving() && BotAI::MayMoveBot(tagger, MoveOwner::Run, "chain_tag_done"))
    {
        tagger->GetMotionMaster()->MoveIdle();
        tagger->StopMoving();
    }
    return true;
}

bool BotPullApproachOrders::StandGround(BotHazard::Hazard const& hazard)
{
    return hazard.Source && !hazard.Source->ToUnit() && !hazard.Frontal && !hazard.Moving && hazard.HalfWidth <= 0.0f && !hazard.LandsAtMs
        && !hazard.TriggerSpellId && !hazard.ReachEntry && !hazard.HasPoint;
}

bool BotPullApproachOrders::GatherWalksThrough(Player* bot, BotHazard::Hazard const& hazard)
{
    if (!bot || !bot->IsAlive() || !bot->isMoving())
        return false;
    // A lasting ground area, or the area of one still to land at a point, that no creature carries along.
    bool const toLand = hazard.HasPoint && !hazard.Frontal && !hazard.Moving && hazard.LandsAtMs;
    if ((StandGround(hazard) || toLand) && OnReliefRun(bot))
        return BotPullApproach::WalksThrough(hazard.Radius, BotPaceOrders::FootSpeed(bot));
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member() || !entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending || !entry->Pull.WalkGather)
        return false;
    if (entry->Tank == bot->GetGUID())
        return bot->IsInCombat() && !entry->Chain.StandAtMs && !entry->Pull.WalkCollapseMs && (StandGround(hazard) || toLand)
            && BotPullApproach::WalksThrough(hazard.Radius, BotPaceOrders::FootSpeed(bot));
    // A member on its way to the wait point, which lies outside the area: the escape would turn it back to where it came from.
    if (!entry->Chain.ChainGathering || !(StandGround(hazard) || toLand || (hazard.HasPoint && !hazard.Frontal && !hazard.Moving && hazard.StrikesAtMs)))
        return false;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    Position const wait = BotPullChainOrders::MemberWaitOf(bot, *entry);
    float x = 0.0f, y = 0.0f;
    BotHazard::GetCentre(hazard, x, y);
    // An area that strikes at its time is walked through when the walk under way, wherever it leads, is out of it by then.
    if (hazard.StrikesAtMs)
    {
        if (!bot->movespline->Initialized() || bot->movespline->Finalized())
            return false;
        G3D::Vector3 const legEnd = bot->movespline->FinalDestination();
        float endX = legEnd.x, endY = legEnd.y, endZ = legEnd.z;
        BotSteer::GetWalkTarget(bot->GetGUID(), legEnd, endX, endY, endZ);
        if (!BotHazard::WalksOutOfStrike(BotHazard::ShapeOf(bot, hazard), bot->GetPositionX(), bot->GetPositionY(), endX, endY, BotPaceOrders::FootSpeed(bot)))
            return false;
    }
    return BotPullApproach::MemberWalksThrough(ai && (ai->Escorting() || ai->StrikeWalking()), BotPullChainRules::AtWait(bot->GetExactDist2d(wait)),
        wait.GetExactDist2d(x, y), hazard.Radius, bot->GetCombatReach(), BotPaceOrders::FootSpeed(bot));
}

bool BotPullApproachOrders::StandTakesGround(Player* tank)
{
    return !*StandGroundRefusal(tank);
}

char const* BotPullApproachOrders::StandGroundRefusal(Player* tank)
{
    if (!tank || !tank->IsAlive())
        return "dead";
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || tank->GetVehicle())
        return "held";
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry)
        return "no_run";
    if (entry->Tank != tank->GetGUID())
        return "not_tank";
    if (entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending)
        return "run_over";
    if (!entry->Chain.StandAtMs)
        return "no_stand";
    if (!entry->Chain.ChainGathering && !entry->Chain.ChainFighting)
        return "chain_over";
    if (getMSTimeDiff(entry->Chain.StandAtMs, getMSTime()) > STAND_LANE_MS)
        return "late";
    return "";
}

bool BotPullApproachOrders::StandStepping(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID())
        return false;
    auto const& steps = entry.Controller()->TankState().StandStep;
    auto const it = steps.find(tank->GetGUID());
    return it != steps.end() && it->second.ChainId == entry->Chain.ChainId && it->second.Stepping
        && getMSTimeDiff(it->second.StepMs, getMSTime()) < STAND_STEP_MAX_MS;
}

namespace
{
    std::mutex JailersLock;
    std::set<uint64> Jailers;           // map << 32 | entry, guarded by JailersLock
    std::atomic<uint32> JailersSeen{ 1 };   // raised when `Jailers` gains one

    uint64 JailerKey(Creature const* creature) { return (uint64(creature->GetMapId()) << 32) | creature->GetEntry(); }

    /// The aura with which \a cast imprisons its targets (`Imprisons`), of its own mechanic; null when it does not.
    SpellInfo const* JailSpellOf(SpellInfo const* cast)
    {
        for (uint32 id = cast->Id - std::min(cast->Id, JAIL_SPELL_IDS); id <= cast->Id + JAIL_SPELL_IDS; ++id)
            if (SpellInfo const* const info = id == cast->Id ? cast : sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE); info && Imprisons(info) && SameName(info, cast))
                return info;
        return nullptr;
    }
}

uint32 BotPullApproachOrders::PrisonEntry(SpellInfo const* cast)
{
    if (SpellInfo const* const jail = JailSpellOf(cast))
        for (SpellEffectInfo const& effect : jail->GetEffects())
            if (effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON)
                if (SpellInfo const* const call = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    for (SpellEffectInfo const& summon : call->GetEffects())
                        if (summon.IsEffect(SPELL_EFFECT_SUMMON) && summon.MiscValue > 0)
                            return uint32(summon.MiscValue);
    return 0;
}

bool BotPullApproachOrders::Jails(Creature const* creature)
{
    // The answer for an entry changes only when a jailer is seen at work (`NoteJailer`): until then a thread answers from what it asked last.
    struct Asked { uint64 Key = 0; uint32 Seen = 0; bool Jails = false; };
    constinit thread_local std::array<Asked, 128> asked{};
    uint64 const key = JailerKey(creature);
    uint32 const seen = JailersSeen.load(std::memory_order_acquire);
    Asked& last = asked[creature->GetEntry() % asked.size()];
    if (last.Seen == seen && last.Key == key)
        return last.Jails;

    static std::unordered_map<uint64, bool> byEntry;    // guarded by JailersLock
    std::lock_guard<std::mutex> guard(JailersLock);
    bool jails = Jailers.count(key) != 0;
    if (!jails)
    {
        auto const [known, isNew] = byEntry.try_emplace(key, false);
        if (isNew)
            for (uint32 const spell : CastsOf(creature))
                if (SpellInfo const* const cast = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                    known->second |= JailSpellOf(cast) != nullptr;
        jails = known->second;
    }
    last = { key, seen, jails };
    return jails;
}

Creature* BotPullApproachOrders::JailerOf(Player const* prisoner)
{
    for (AuraType const type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* const effect : prisoner->GetAuraEffectsByType(type))
        {
            Unit* const caster = effect->GetCaster();
            Creature* const jailer = caster ? caster->ToCreature() : nullptr;
            if (!jailer || jailer->IsControlledByPlayer())
                continue;
            // The root that summons the prison, not another one the member stands in (a net).
            if (std::any_of(effect->GetSpellInfo()->GetEffects().begin(), effect->GetSpellInfo()->GetEffects().end(), [](SpellEffectInfo const& spellEffect)
                { return spellEffect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON; }))
                return jailer;
        }
    return nullptr;
}

void BotPullApproachOrders::NoteJailer(Player const* prisoner, Creature const* prison)
{
    Creature const* const jailer = JailerOf(prisoner);
    if (!jailer || jailer == prison)
        return;
    std::lock_guard<std::mutex> guard(JailersLock);
    if (Jailers.insert(JailerKey(jailer)).second)
        JailersSeen.fetch_add(1, std::memory_order_release);
}

namespace
{
    /// How far \a info strikes every enemy round its caster, 0 for a spell that does not.
    float StrikeRadiusYd(Creature const* caster, SpellInfo const* info)
    {
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect() && effect.IsTargetingArea() && effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER)
                for (SpellTargetIndex const index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
                    radius = std::max(radius, effect.CalcRadius(const_cast<Creature*>(caster), index).Max);
        return radius;
    }

    /// When \a creature ends its next cast of \a info: its script's timer has run out by then, the spell is off its cooldown (the script of another cast
    /// may have set one) and the cast under way is over.
    int32 NextCastEndsMs(Creature const* creature, SmartScriptHolder const& holder, SpellInfo const* info)
    {
        int64 const cooldownMs = duration_cast<Milliseconds>(creature->GetSpellHistory()->GetRemainingCooldown(info)).count();
        int32 startsMs = int32(std::min<int64>(std::max<int64>(holder.timer, cooldownMs), HOUR * IN_MILLISECONDS));
        if (Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->getState() == SPELL_STATE_PREPARING)
            startsMs = std::max(startsMs, spell->GetTimer());
        return startsMs + int32(info->CalcCastTime());
    }
}

int32 BotPullApproachOrders::JailerStrikesMs(Creature const* jailer, float* radiusYd, uint32* spellId)
{
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(jailer->AI());
    if (!ai)
        return -1;
    // The strike under way.
    if (Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->getState() == SPELL_STATE_PREPARING
        && !spell->GetSpellInfo()->IsPositive() && !JailSpellOf(spell->GetSpellInfo()))
        if (float const yd = StrikeRadiusYd(jailer, spell->GetSpellInfo()); yd > 0.0f)
        {
            if (radiusYd)
                *radiusYd = yd;
            if (spellId)
                *spellId = spell->GetSpellInfo()->Id;
            return std::max(spell->GetTimer(), 0);
        }
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE); info && !info->IsPositive() && !JailSpellOf(info))
                if (int32 const ms = NextCastEndsMs(jailer, holder, info); next < 0 || ms < next)
                {
                    next = ms;
                    if (radiusYd)
                        *radiusYd = StrikeRadiusYd(jailer, info);
                    if (spellId)
                        *spellId = info->Id;
                }
    return next;
}

float BotPullApproachOrders::JailerStrikeYd(Creature const* jailer, Player const* member)
{
    float const yd = member->GetExactDist2d(jailer);
    uint32 spell = 0;
    int32 const strikesMs = jailer->GetVictim() == member ? JailerStrikesMs(jailer, nullptr, &spell) : -1;
    SpellInfo const* const info = strikesMs >= 0 ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    if (!info || jailer->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED))
        return yd;
    // It stands for the cast; a strike under way has no walk left.
    float const walkYd = jailer->GetSpeed(MOVE_RUN) * float(std::max(0, strikesMs - int32(info->CalcCastTime()))) / 1000.0f;
    return std::max(std::min(yd, jailer->GetMeleeRange(member)), yd - walkYd);
}

bool BotPullApproachOrders::OutlivesStrike(Creature const* jailer, Player* member)
{
    float yd = 0.0f;
    uint32 spell = 0;
    if (JailerStrikesMs(jailer, &yd, &spell) < 0 || yd <= 0.0f)
        return false;
    float leftPct = sBotRotationMgr->HealthLeftPct(const_cast<Creature*>(jailer), spell, member);
    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE); info && info->HasAura(SPELL_AURA_MOD_STUN) && info->GetDuration() > 0
        && sBotLfgMgr->IsPartyTank(member))
    {
        BotRotationMgr::HealProjection projection;
        sBotRotationMgr->ProjectedHealthPct(member, member, &projection, uint32(info->GetDuration()), false);
        leftPct -= BotPullJail::StunnedLossPct(projection.RateLossPct, float(member->m_activePlayerData->DodgePercentage) + float(member->m_activePlayerData->ParryPercentage));
    }
    // A strike that takes nothing off a member without a tank's armor is one of unknown damage.
    return BotPullJail::Outlives(leftPct) && (sBotLfgMgr->IsPartyTank(member) || leftPct < member->GetHealthPct());
}

bool BotPullApproachOrders::StruckInPrison(Player* tank, Player* member, Position const& at)
{
    for (auto const& [guid, combat] : tank->GetCombatManager().GetPvECombatRefs())
    {
        Creature* const jailer = combat->GetOther(tank)->ToCreature();
        if (!jailer || !jailer->IsAlive() || !Jails(jailer) || jailer->GetVictim() != tank || jailer->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED))
            continue;
        float strikeYd = 0.0f;
        uint32 spell = 0;
        int32 const strikesMs = JailerStrikesMs(jailer, &strikeYd, &spell);
        SpellInfo const* const info = strikesMs >= 0 && strikeYd > 0.0f ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
        // It stands for the cast: one under way strikes where it is.
        if (!info || strikesMs <= int32(info->CalcCastTime()) || strikesMs > int32(BotPullJail::CLEAR_HOLD_MS) || OutlivesStrike(jailer, member))
            continue;
        float const reachYd = jailer->GetMeleeRange(tank), wayYd = jailer->GetExactDist2d(at);
        // It comes straight to its melee reach of the tank there.
        float const share = wayYd > reachYd ? (wayYd - reachYd) / wayYd : 0.0f;
        float const x = jailer->GetPositionX() + (at.GetPositionX() - jailer->GetPositionX()) * share;
        float const y = jailer->GetPositionY() + (at.GetPositionY() - jailer->GetPositionY()) * share;
        if (member->GetExactDist2d(x, y) <= strikeYd + member->GetCombatReach() + 1.0f)
            return true;
    }
    return false;
}

namespace
{
    /// The jailers that fight \a bot's party; none for a raid.
    std::set<Creature*> JailersOf(Player const* bot)
    {
        std::set<Creature*> jailers;
        Group const* const group = bot ? bot->GetGroup() : nullptr;
        if (!group || group->isRaidGroup())
            return jailers;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap())
                for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                        && BotPullApproachOrders::Jails(creature))
                        jailers.insert(creature);
        return jailers;
    }

    /// Whether a cast of \a jailer that is no prison is under way and strikes round it.
    bool StrikeRuns(Creature const* jailer)
    {
        Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        return spell && spell->getState() == SPELL_STATE_PREPARING && !spell->GetSpellInfo()->IsPositive() && !JailSpellOf(spell->GetSpellInfo())
            && StrikeRadiusYd(jailer, spell->GetSpellInfo()) > 0.0f;
    }
}

bool BotPullApproachOrders::JailerFights(Player* bot)
{
    return !JailersOf(bot).empty();
}

bool BotPullApproachOrders::JailerAhead(Player const* bot)
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || run->MapId != bot->GetMapId() || run->Ending)
        return false;
    auto const waits = [](Creature const* creature) { return creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && Jails(creature); };
    for (std::size_t i = run->Pull.WalkLegIdx; i < run->Pull.WalkLegs.size(); ++i)
        if (waits(ObjectAccessor::GetCreature(*bot, run->Pull.WalkLegs[i].Target))
            || std::any_of(run->Pull.WalkLegs[i].Members.begin(), run->Pull.WalkLegs[i].Members.end(), [&](ObjectGuid const& guid) { return waits(ObjectAccessor::GetCreature(*bot, guid)); }))
            return true;
    BotDungeonRoute::Route const* const route = run->PullRoute.Route.get();
    if (!route)
        return false;
    uint32 ahead = 0;
    for (BotDungeonRoute::Pull const& pull : route->Pulls)
    {
        bool stands = false;
        for (uint64 const spawn : pull.Spawns)
        {
            auto const range = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
            {
                if (waits(it->second))
                    return true;
                stands = stands || (it->second->IsInWorld() && it->second->IsAlive() && !it->second->IsInCombat());
            }
        }
        if (stands && ++ahead >= JAILER_AHEAD_PULLS)
            return false;
    }
    return false;
}

bool BotPullApproachOrders::JailerHolds(Player* bot)
{
    std::set<Creature*> const jailers = JailersOf(bot);
    return std::any_of(jailers.begin(), jailers.end(), [](Creature const* jailer) { return !BotPullJail::NearlyDead(jailer->GetHealthPct()); });
}

std::optional<BotPullApproachOrders::JailerStrike> BotPullApproachOrders::KeepsClearOf(Player* bot)
{
    std::optional<JailerStrike> first;
    for (Creature* const jailer : JailersOf(bot))
    {
        JailerStrike strike{ jailer };
        strike.StrikeMs = JailerStrikesMs(jailer, &strike.Yd);
        if (strike.Yd > 0.0f && StrikeRuns(jailer) && (!first || strike.StrikeMs < first->StrikeMs))
            first = strike;
    }
    return first;
}

bool BotPullApproachOrders::JailerStrikesRound(Player* bot)
{
    for (Creature const* const jailer : JailersOf(bot))
        if (float yd = 0.0f; JailerStrikesMs(jailer, &yd) >= 0 && yd > 0.0f)
            return true;
    return false;
}

int32 BotPullApproachOrders::PrisonLandsMs(Creature const* jailer)
{
    // A cast of it under way that imprisons.
    if (Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && JailSpellOf(spell->GetSpellInfo()))
        return std::max(spell->GetTimer(), 0);
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(jailer->AI());
    if (!ai)
        return -1;
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE); info && JailSpellOf(info))
                if (int32 const ms = NextCastEndsMs(jailer, holder, info); next < 0 || ms < next)
                    next = ms;
    return next;
}

int32 BotPullApproachOrders::MusterMs(Player const* bot)
{
    int32 next = -1;
    for (Creature const* const jailer : JailersOf(bot))
        if (int32 const ms = PrisonLandsMs(jailer); BotPullJail::Musters(ms, JailerStrikesMs(jailer), StrikeRuns(jailer)) && (next < 0 || ms < next))
            next = ms;
    return next;
}

int32 BotPullApproachOrders::NextPrisonMs(Player const* bot)
{
    int32 next = -1;
    for (Creature const* const jailer : JailersOf(bot))
        if (int32 const ms = PrisonLandsMs(jailer); ms >= 0 && (next < 0 || ms < next))
            next = ms;
    return next;
}

std::optional<BotPullApproachOrders::PrisonStrike> BotPullApproachOrders::StrikeInPrison(Player const* member)
{
    std::optional<PrisonStrike> first;
    for (Creature* const jailer : JailersOf(member))
    {
        int32 const prisonMs = PrisonLandsMs(jailer);
        PrisonStrike strike;
        float yd = 0.0f;
        int32 const strikesMs = JailerStrikesMs(jailer, &yd, &strike.Spell);
        SpellInfo const* const info = strikesMs >= 0 && yd > 0.0f ? sSpellMgr->GetSpellInfo(strike.Spell, DIFFICULTY_NONE) : nullptr;
        if (prisonMs < 0 || !info || (first && uint32(prisonMs) >= first->PrisonMs))
            continue;
        strike.Jailer = jailer;
        strike.PrisonMs = uint32(prisonMs);
        // It casts one after the other.
        strike.StrikeMs = uint32(std::max(strikesMs, prisonMs + int32(info->CalcCastTime())));
        if (strike.StrikeMs - strike.PrisonMs <= uint32(BotPullJail::CLEAR_HOLD_MS))
            first = strike;
    }
    return first;
}

bool BotPullApproachOrders::Imprisoned(Player const* member)
{
    for (AuraType const type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
            if (std::any_of(effect->GetSpellInfo()->GetEffects().begin(), effect->GetSpellInfo()->GetEffects().end(),
                [](SpellEffectInfo const& spellEffect) { return spellEffect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON; }))
                return true;
    return false;
}

bool BotPullApproachOrders::HeldApart(Player const* member)
{
    Group const* const group = member->GetGroup();
    if (!group || group->isRaidGroup() || !Imprisoned(member))
        return false;
    bool reached = true;
    float tankYd = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const other = reference.GetSource(); other && other != member && other->IsInWorld() && other->IsAlive() && other->GetMap() == member->GetMap())
        {
            if (sBotRotationMgr->IsPartyHealer(other))
                reached = other->IsWithinDistInMap(member, sBotRotationMgr->HealRange(other)) && other->IsWithinLOSInMap(member);
            if (sBotLfgMgr->IsPartyTank(other))
                tankYd = other->GetExactDist2d(member);
        }
    return BotHeldMember::Apart(reached, tankYd);
}

bool BotPullApproachOrders::AtGatherStand(Player* bot)
{
    if (!bot)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending || !entry->Chain.StandAtMs
        || (!entry->Chain.ChainGathering && !entry->Chain.ChainFighting))
        return false;
    return getMSTimeDiff(entry->Chain.StandAtMs, getMSTime()) <= STAND_LANE_MS;
}

bool BotPullApproachOrders::BroughtIn(Player* bot, Unit const* caster)
{
    if (!AtGatherStand(bot))
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    Player const* const tank = ObjectAccessor::GetPlayer(*bot, entry->Tank);
    return tank && tank->IsAlive() && BotPullApproach::BroughtIn(true, !caster->isMoving(), tank->GetExactDist2d(caster));
}

bool BotPullApproachOrders::StandOwns(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending)
        return false;
    BotTankOrders::StandStepState& state = entry.Controller()->TankState().StandStep[tank->GetGUID()];
    if (state.ChainId == entry->Chain.ChainId)
        state.PostureMs = getMSTime();
    return Stand(*entry.Controller(), tank, *entry, "posture");
}
