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

#include "BotAIInternal.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotFloor.h"
#include "BotGapCloser.h"
#include "BotGroundWalk.h"
#include "BotHealerReach.h"
#include "BotLfgMgr.h"
#include "BotPatrolOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotTankFacing.h"
#include "BotShelterPlan.h"
#include "BotStandOpener.h"
#include "BotTankOrders.h"
#include "BotWakeGate.h"
#include "BotWayOrders.h"
#include <utility>

namespace
{

    // How often the fight's posture re-states itself while it lasts. The line is
    // the evidence for "where does each role stand" (a movement generator's state
    // cannot be read from outside a running server), so a lasting posture keeps
    // naming itself with the fresh distance and threat - the same throttle the
    // threat hold uses below.
    constexpr uint32 BOT_COMBAT_POSTURE_RELOG_MS = 10000;

    // The posture line also re-states itself when the geometry it reports changes (a
    // melee bot crossing the target's flank, a tank's count of attackers behind it), but never
    // more often than this.
    constexpr uint32 BOT_COMBAT_POSTURE_GEOMETRY_RELOG_MS = 1000;

    // How often a tank may step back to bring the attackers behind it into its front arc
    // (NPCBots `AdjustTankingPosition`), drawn per step from this interval.
    constexpr uint32 BOT_TANK_STEP_MIN_MS = 2000;
    // The tank's step off attackers behind it: the attackers within this many yards count, the step is at least this
    // long, and this many bearings round the tank are tried.
    constexpr float BOT_TANK_STEP_PACK_YD = 12.0f;
    constexpr float BOT_TANK_STEP_MIN_YD = 5.0f;
    constexpr float BOT_TANK_STEP_GAIN = 2.0f;
    constexpr uint32 BOT_TANK_STEP_DIRECTIONS = 12;
    constexpr uint32 BOT_TANK_STEP_MAX_MS = 4000;
    /// How long a melee damage dealer leaves a target with no dry spot in reach once it took another that stands dry.
    constexpr uint32 BOT_MELEE_DRY_GIVE_BACK_MS = 5000;
    /// In the melee gate's own mode the spot is re-picked when the target stands this far from where it stood
    /// at the pick, at most this often (a held spot is re-tested every `BOT_FOLLOW_GATE_TEST_MS`).
    constexpr float BOT_MELEE_GATE_REPICK_YD = 1.5f;
    constexpr uint32 BOT_MELEE_GATE_REPICK_MS = 250;
    /// A member with no allowed spot at melee reach that stands inside a radius steps out up to this far, at
    /// most this many points tested.
    constexpr float BOT_MELEE_GATE_STEP_MAX_YD = 10.0f;
    constexpr uint32 BOT_MELEE_GATE_STEP_MAX_TESTS = 20;
    /// A member standing still this long short of its spot (more than BOT_MELEE_GATE_SHORT_YD from it, or out
    /// of melee reach of the target) gives the spot up and picks again, never within BOT_MELEE_GATE_FAILED_YD of it.
    constexpr uint32 BOT_MELEE_GATE_SHORT_MS = 2000;
    constexpr float BOT_MELEE_GATE_SHORT_YD = 1.0f;
    constexpr float BOT_MELEE_GATE_FAILED_YD = 1.5f;

    /// The end of a walk from \a start to \a end lies under the target's floor with no way back (see above).
    bool EndBelowCut(Player* bot, G3D::Vector3 const& start, G3D::Vector3 const& end, float targetZ, uint32& pathType)
    {
        pathType = 0;
        if (end.z >= targetZ - BOT_LEDGE_DROP_Z_YD || end.z >= start.z - BOT_LEDGE_DROP_Z_YD)
            return false;
        PathGenerator back(bot);
        back.CalculatePath(end.x, end.y, end.z, start.x, start.y, start.z, false);
        pathType = uint32(back.GetPathType());
        return !(back.GetPathType() & PATHFIND_NORMAL) || (back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE));
    }

    /// The bot walks to (x, y, z) on the navmesh: a complete path that ends on the point (a spot on another
    /// floor, under a ledge or across a gap the mesh does not join is no spot to walk to).
    bool MeleeGateReaches(Player* bot, float x, float y, float z)
    {
        if (bot->GetExactDist(x, y, z) <= 0.5f)
            return true;
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            return false;
        G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
        if (std::hypot(end.x - x, end.y - y) > 1.0f || std::fabs(end.z - z) > 2.0f)
            return false;
        // A walk that steps off a ledge (Shadowfang Keep's hall floor into the pocket under it) is no walk.
        float dx, dy, dz, ddz;
        return !PointsLedgeDrop(path.GetPath(), z, dx, dy, dz, ddz);
    }
}


bool BotAI::MeleeGateHolds(Unit* target, float wantRel)
{
    if (!me->GetMap()->IsDungeon() || !BotWakeGate::InRunOnMap(me))
    {
        _meleeGateOwn = _meleeGateHeld = _meleeGateSpotSet = false;
        _meleeGateTarget.Clear();
        return false;
    }

    uint32 const now = getMSTime();
    if (target->GetGUID() != _meleeGateTarget)
    {
        _meleeGateTarget = target->GetGUID();
        _meleeGateNextMs = 0;
        _meleeGateOwn = _meleeGateHeld = _meleeGateSpotSet = _meleeGateFailedSet = false;
        _meleeGateSplineId = 0;
        _meleeGateShortSinceMs = 0;
    }

    MotionMaster* const motion = me->GetMotionMaster();
    Creature* nearest = nullptr;
    float margin = 0.0f;

    if (!_meleeGateOwn)
    {
        // The chase's own move. Its stand point turns with the target's facing (`ChaseAngle` is relative to
        // it) and a plain chase ends where its shortened path does, so the end of every spline it runs (a re-path when the
        // target moved or turned, a facing relaunch) is tested, not only the sampled point below.
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE && me->movespline->Initialized()
            && !me->movespline->Finalized() && me->movespline->GetId() != _meleeGateSplineId)
        {
            _meleeGateSplineId = me->movespline->GetId();
            G3D::Vector3 const end = me->movespline->FinalDestination();
            if (!BotWakeGate::MemberSpotClear(me, end.x, end.y, end.z, nearest, margin))
            {
                _meleeGateOwn = true;
                MeleeGatePick(target, wantRel, "chase_end", nearest, margin, end.x, end.y, end.z);
                return true;
            }
            // The walk to the end is tested too, against the encounter bosses not yet engaged: a chase that leads round
            // a pit or a ledge to a target below it can pass inside a boss's aggro radius on the way and pull it.
            float px = 0.0f, py = 0.0f, pz = 0.0f;
            if (Creature* const boss = BotWakeGate::PathEntersUnengagedBoss(me, me->movespline->GetPathPoints(), px, py, pz, margin, target))
            {
                _meleeGateOwn = true;
                MeleeGatePick(target, wantRel, "chase_path", boss, margin, px, py, pz);
                return true;
            }
            // A chase spline that steps off a ledge under the target's floor (Shadowfang Keep: the path along
            // the hall floor polygon's edge, its ground search at the floor's collision hole 2 yd lower) is refused too.
            auto const& pts = me->movespline->GetPathPoints();
            float dropX = end.x, dropY = end.y, dropZ = end.z, dz = 0.0f;
            uint32 backType = 0;
            char const* rule = nullptr;
            if (PointsLedgeDrop(pts, target->GetPositionZ(), dropX, dropY, dropZ, dz))
                rule = "step";
            else if (!pts.empty() && EndBelowCut(me, pts.front(), end, target->GetPositionZ(), backType))
            {
                rule = "end_below";
                dz = end.z - pts.front().z;
            }
            if (rule)
            {
                _meleeGateOwn = true;
                _meleeGateDropRule = rule;
                _meleeGateDropDz = dz;
                _meleeGateDropBackType = backType;
                _meleeGateDropPoints = uint32(pts.size());
                MeleeGatePick(target, wantRel, "ledge_drop", nullptr, 0.0f, dropX, dropY, dropZ);
                return true;
            }
        }

        if (now < _meleeGateNextMs)
            return false;
        _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

        // The chase's stand: melee reach from the target on the wanted angle (relative to the target's facing, as
        // `ChaseAngle` is); a plain chase comes in on the bot's own side.
        float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
        float const a = target->GetOrientation() + wantRel;
        float const x = target->GetPositionX() + std::cos(a) * reach;
        float const y = target->GetPositionY() + std::sin(a) * reach;
        float const z = target->GetPositionZ();
        if (!BotWakeGate::MemberMoveAllowed(me, x, y, z, "melee_chase"))
        {
            BotWakeGate::MemberSpotClear(me, x, y, z, nearest, margin);
            _meleeGateOwn = true;
            MeleeGatePick(target, wantRel, "wanted", nearest, margin, x, y, z);
            return true;
        }
        // The spot the bot stands on (or passes), whatever move took it there.
        if (!BotWakeGate::MemberSpotClear(me, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), nearest, margin))
        {
            _meleeGateOwn = true;
            MeleeGatePick(target, wantRel, "own_spot", nearest, margin, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            return true;
        }
        return false;
    }

    // The gate's own mode: the bot walks to or stands on the spot it picked (fixed in world space), or stands out.
    // A walk to the spot that passes inside an un-engaged encounter boss's aggro radius is stopped: the member stands
    // out where it is and looks for a spot again on the gate's test clock.
    if (me->movespline->Initialized() && !me->movespline->Finalized() && me->movespline->GetId() != _meleeGateSplineId)
    {
        _meleeGateSplineId = me->movespline->GetId();
        float px = 0.0f, py = 0.0f, pz = 0.0f;
        if (Creature* const boss = BotWakeGate::PathEntersUnengagedBoss(me, me->movespline->GetPathPoints(), px, py, pz, margin, target))
        {
            motion->MoveIdle();
            me->StopMoving();
            _meleeGateSpotSet = false;
            _meleeGateHeld = true;
            _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;
            BotEvent("Group", "pull", "melee_gate").Bot(me).Str("why", "walk_path").Str("result", "stand")
                .Str("target", target->GetName()).UInt("entry", target->GetEntry())
                .Str("nearest_name", boss->GetName()).UInt("nearest_entry", boss->GetEntry()).Real("margin_yd", margin)
                .Real("x", px).Real("y", py).Real("z", pz).Emit();
            FaceForAction(me, target);
            return true;
        }
    }
    bool repick = false;
    char const* why = "";
    float testX = me->GetPositionX(), testY = me->GetPositionY(), testZ = me->GetPositionZ();
    if (now >= _meleeGateNextMs)
    {
        _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;
        if (_meleeGateSpotSet)
            _meleeGateSpot.GetPosition(testX, testY, testZ);
        if (!BotWakeGate::MemberSpotClear(me, testX, testY, testZ, nearest, margin))
        {
            repick = true;
            why = _meleeGateSpotSet ? "spot" : "own_spot";
        }
        else if (_meleeGateHeld)
            repick = true;   // a member standing out looks for a melee spot again
    }
    if (!repick && _meleeGateSpotSet && !_meleeGateHeld && getMSTimeDiff(_meleeGatePickMs, now) >= BOT_MELEE_GATE_REPICK_MS
        && target->GetExactDist(_meleeGateTargetAt) > BOT_MELEE_GATE_REPICK_YD)
        repick = true;
    // A walk that ended short of the spot (or a spot the target no longer stands in reach of): given up and re-picked.
    bool const standing = !me->movespline->Initialized() || me->movespline->Finalized();
    if (!repick && _meleeGateSpotSet && !_meleeGateHeld && standing
        && (me->GetExactDist(_meleeGateSpot) > BOT_MELEE_GATE_SHORT_YD || !me->IsWithinMeleeRange(target)))
    {
        if (!_meleeGateShortSinceMs)
            _meleeGateShortSinceMs = now ? now : 1;
        else if (getMSTimeDiff(_meleeGateShortSinceMs, now) >= BOT_MELEE_GATE_SHORT_MS)
        {
            repick = true;
            why = "unreached";
            _meleeGateFailedSet = true;
            _meleeGateFailed = _meleeGateSpot;
            _meleeGateSpot.GetPosition(testX, testY, testZ);
        }
    }
    else
        _meleeGateShortSinceMs = 0;
    if (repick)
    {
        _meleeGateShortSinceMs = 0;
        MeleeGatePick(target, wantRel, why, nearest, margin, testX, testY, testZ);
        return true;
    }

    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        // Another layer installed a chase: the spot's walk replaces it.
        if (_meleeGateSpotSet && me->GetExactDist(_meleeGateSpot) > 0.5f)
            {
                float gx = _meleeGateSpot.GetPositionX(), gy = _meleeGateSpot.GetPositionY(), gz = _meleeGateSpot.GetPositionZ();
                BotEncounter::DetourFor(me, gx, gy, gz);
                if (MayMove(MoveOwner::Stand, "melee_gate"))
                    motion->MovePoint(0, gx, gy, gz);
            }
        else
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    _meleeChaseGenerator = nullptr;
    if (active != POINT_MOTION_TYPE || me->movespline->Finalized())
        FaceForAction(me, target);
    return true;
}

void BotAI::MeleeGatePick(Unit* target, float wantRel, char const* why, Creature* nearest, float margin, float testX, float testY,
    float testZ)
{
    uint32 const now = getMSTime();
    _meleeGatePickMs = now;
    _meleeGateTargetAt = target->GetPosition();
    bool const wasHeld = _meleeGateHeld;

    // The spots at melee reach round the target, the wanted angle first, then the nearest ones either side of it.
    BotSpotPicker picker(me);
    std::vector<BotHazard::Hazard> impacts = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    std::erase_if(impacts, [](BotHazard::Hazard const& hazard) { return !BotHazard::IsImpactGround(hazard); });
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    bool found = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f, pickMargin = 0.0f, offDeg = 0.0f;
    Creature* pickNearest = nullptr;
    uint32 tested = 0;
    for (uint32 k = 0; k <= 6 && !found; ++k)
        for (float sign : { 1.0f, -1.0f })
        {
            float const rel = wantRel + sign * float(k) * float(M_PI) / 6.0f;
            float x, y, z;
            if (picker.MeleeGround(target, reach, target->GetOrientation() + rel, x, y, z)
                && z >= target->GetPositionZ() - BOT_LEDGE_DROP_Z_YD
                && picker.Sees(target, x, y, z) && !picker.InTeleportTrigger(x, y, z) && !BotHazard::GroundAt(me, impacts, x, y)
                && (!_meleeGateFailedSet || _meleeGateFailed.GetExactDist(x, y, z) > BOT_MELEE_GATE_FAILED_YD))
            {
                ++tested;
                Creature* n = nullptr;
                float m = 0.0f;
                if (BotWakeGate::MemberSpotClear(me, x, y, z, n, m) && MeleeGateReaches(me, x, y, z))
                {
                    px = x, py = y, pz = z, pickMargin = m, pickNearest = n, offDeg = float(k) * 30.0f;
                    found = true;
                    break;
                }
            }
            if (k == 0 || k == 6)
                break;   // one point for the wanted angle and for its opposite
        }

    // None: a member standing inside a radius steps out of it (away from the creature that reaches it, the shortest
    // step first); one standing clear stands.
    bool stepped = false;
    if (!found)
    {
        Creature* hereNearest = nullptr;
        float hereMargin = 0.0f;
        if (!BotWakeGate::MemberSpotClear(me, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), hereNearest, hereMargin)
            && hereNearest)
        {
            float const away = hereNearest->GetAbsoluteAngle(me);
            uint32 stepTests = 0;
            for (float r = 2.0f; r <= BOT_MELEE_GATE_STEP_MAX_YD && !stepped && stepTests < BOT_MELEE_GATE_STEP_MAX_TESTS; r += 2.0f)
                for (float off : { 0.0f, 0.5236f, -0.5236f, 1.0472f, -1.0472f, 1.5708f, -1.5708f })
                {
                    float x, y, z;
                    if (!picker.Ground(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), r, away + off, x, y, z)
                        || std::fabs(z - me->GetPositionZ()) > 3.0f || z < me->GetPositionZ() - BOT_LEDGE_DROP_Z_YD
                        || !me->IsWithinLOS(x, y, z + 2.0f) || picker.InTeleportTrigger(x, y, z))
                        continue;
                    if (++stepTests > BOT_MELEE_GATE_STEP_MAX_TESTS)
                        break;
                    Creature* n = nullptr;
                    float m = 0.0f;
                    if (BotWakeGate::MemberSpotClear(me, x, y, z, n, m) && MeleeGateReaches(me, x, y, z))
                    {
                        px = x, py = y, pz = z, pickMargin = m, pickNearest = n;
                        stepped = true;
                        break;
                    }
                }
            tested += stepTests;
        }
    }

    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    _meleeChaseGenerator = nullptr;
    if (found || stepped)
    {
        _meleeGateSpotSet = true;
        _meleeGateHeld = !found;
        _meleeGateSpot.Relocate(px, py, pz);
        if (me->GetExactDist(px, py, pz) > 0.5f)
            {
                float dx = px, dy = py, dz = pz;
                BotEncounter::DetourFor(me, dx, dy, dz);
                if (MayMove(MoveOwner::Stand, "melee_spot"))
                    motion->MovePoint(0, dx, dy, dz);
            }
        else if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    else
    {
        _meleeGateSpotSet = false;
        _meleeGateHeld = true;
        if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    FaceForAction(me, target);

    // One row per refusal; a routine re-pick only when it leaves the bot out of melee reach.
    if (!*why && (found || wasHeld))
        return;
    BotEvent row("Group", "pull", "melee_gate");
    row.Bot(me).Str("what", found ? "spot" : (stepped ? "step_out" : "stand")).Str("why", *why ? why : "repick")
        .Str("target", target->GetName()).UInt("target_entry", target->GetEntry())
        .Real("test_x", testX).Real("test_y", testY).Real("test_z", testZ);
    if (Group const* group = me->GetGroup())
        row.Str("group", group->GetGUID().ToString());
    if (nearest)
        row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
            .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(testX, testY))
            .Real("nearest_aggro_yd", nearest->GetAttackDistance(me)).Real("margin_yd", margin)
            .Real("bot_yd3d", nearest->GetExactDist(me))
            .Real("core_aggro_yd", nearest->GetAttackDistance(me) + nearest->GetCombatReach() + me->GetCombatReach());
    row.UInt("tested", tested);
    if (!std::strcmp(why, "ledge_drop"))
        row.Str("drop_rule", _meleeGateDropRule).Real("drop_dz", _meleeGateDropDz).UInt("drop_back_path_type", _meleeGateDropBackType)
            .UInt("spline_points", _meleeGateDropPoints).Real("bot_z", me->GetPositionZ()).Real("target_z", target->GetPositionZ());
    if (found || stepped)
    {
        row.Real("x", px).Real("y", py).Real("z", pz).Real("walk_yd", me->GetExactDist(px, py, pz)).Real("angle_off_deg", offDeg)
            .Real("victim_yd", target->GetExactDist(px, py, pz));
        if (pickNearest)
            row.Str("pick_nearest_name", pickNearest->GetName()).Real("pick_margin_yd", pickMargin)
                .Real("pick_nearest_yd3d", pickNearest->GetExactDist(px, py, pz));
    }
    row.Emit();
}

bool BotAI::MeleeChaseSpotReaches(Unit* target, float const* angle, uint32& pathType, float& endTargetYd, bool& unsafe,
    bool* crossesNoGo, Position* spot)
{
    // The chase generator's own destination (`ChaseMovementGenerator::Update`): the near point at the angle at contact
    // distance, its ground recovered from above the target; without an angle the target's centre.
    float x, y, z;
    if (angle)
    {
        target->GetNearPoint(me, x, y, z, CONTACT_DISTANCE, target->ToAbsoluteAngle(*angle));
        PathGenerator::RecoverGroundSurface(me, x, y, target->GetPositionZ(), z);
    }
    else
        target->GetPosition(x, y, z);
    if (spot)
        spot->Relocate(x, y, z);
    PathGenerator path(me);
    bool const ok = path.CalculatePath(x, y, z, false);
    pathType = uint32(path.GetPathType());
    Movement::PointsArray const& points = path.GetPath();
    G3D::Vector3 const end = points.empty() ? G3D::Vector3(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()) : points.back();
    endTargetYd = target->GetExactDist(end.x, end.y, end.z);

    // Neither the walk nor its end enters the encounter's no-go disk or a ground hazard of the fight.
    unsafe = false;
    bool crosses = false;
    BotEncounter::NoGo noGo;
    if (BotEncounter::ActiveNoGo(me, noGo))
    {
        float const clearance = me->GetCombatReach() + 1.0f;
        float wx = 0.0f;
        float wy = 0.0f;
        for (std::size_t i = 1; i < points.size() && !crosses; ++i)
            crosses = BotEncounter::InsideNoGo(noGo, points[i].x, points[i].y, clearance)
                || BotEncounter::NoGoDetour(noGo, clearance, points[i - 1].x, points[i - 1].y, points[i].x, points[i].y, wx, wy);
        unsafe = crosses
            || EncounterSpotInHazard(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE), noGo.Rule, end.x, end.y, 0.5f);
    }
    bool const reaches = ok && !(pathType & PATHFIND_NOPATH) && endTargetYd <= me->GetMeleeRange(target) - 0.5f;
    // A path that reaches but runs through the disk: the walk round it (`EncounterMoveTo`) gets there.
    if (crossesNoGo)
        *crossesNoGo = reaches && crosses
            && !EncounterSpotInHazard(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE), noGo.Rule, end.x, end.y, 0.5f);
    return reaches && !unsafe;
}

void BotAI::MeleeReachFallback(Unit* target, float& wantAngle, float& wantTolerance, bool& wantBehind)
{
    uint32 wantType = 0;
    float wantEndYd = 0.0f;
    bool wantUnsafe = false;
    if (MeleeChaseSpotReaches(target, &wantAngle, wantType, wantEndYd, wantUnsafe))
    {
        _meleeFallback.Detour = false;
        // The spot is reached, yet the chase stands: the row names what holds it (the chase is re-issued as before).
        uint32 const now = getMSTime();
        if (getMSTimeDiff(_meleeFallback.LogMs, now) >= 10000)
        {
            _meleeFallback.LogMs = now;
            MovementGenerator const* const active = me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_spot_stuck").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("angle_deg", wantAngle * (180.0f / float(M_PI))).UInt("path_type", wantType)
                .Real("end_target_yd", wantEndYd).Real("distance", me->GetExactDist(target)).Real("melee_range", me->GetMeleeRange(target))
                .UInt("active_type", uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
                .Bool("ours", static_cast<void const*>(active) == _meleeChaseGenerator).Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT))
                .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Bool("cast_holds", me->IsMovementPreventedByCasting())
                .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Emit();
        }
        return;
    }

    // The spots round the target in the order they are preferred: behind, the flanks, the front quarters, the front.
    struct Spot
    {
        float Angle, Tolerance;
    };
    Spot const spots[] = {
        { float(M_PI), BOT_MELEE_BEHIND_TOLERANCE },
        { float(M_PI) * 0.75f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.25f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.5f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.5f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.25f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.75f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { 0.0f, BOT_DPS_MELEE_SIDE_TOLERANCE },
    };
    uint32 tested = 0;
    int32 pick = -1;
    bool plain = false;
    uint32 pickType = 0;
    float pickEndYd = 0.0f;
    // The first spot whose path reaches it only through the no-go disk: walked to round the disk when nothing else reaches.
    bool detour = false;
    Position detourSpot;
    auto test = [&](float const* angle)
    {
        bool unsafe = false;
        bool crosses = false;
        Position spot;
        bool const reaches = MeleeChaseSpotReaches(target, angle, pickType, pickEndYd, unsafe, &crosses, &spot);
        if (!reaches && crosses && !detour)
        {
            detour = true;
            detourSpot = spot;
        }
        return reaches;
    };
    {
        bool unsafe = false;
        bool crosses = false;
        Position spot;
        uint32 type = 0;
        float endYd = 0.0f;
        MeleeChaseSpotReaches(target, &wantAngle, type, endYd, unsafe, &crosses, &spot);
        if (crosses)
        {
            detour = true;
            detourSpot = spot;
        }
    }
    for (int32 i = 0; i < int32(std::size(spots)) && pick < 0; ++i)
    {
        if (std::fabs(spots[i].Angle - wantAngle) < 0.01f)
            continue;
        ++tested;
        if (test(&spots[i].Angle))
            pick = i;
    }
    if (pick < 0)
        plain = test(nullptr);

    char const* const chosen = pick >= 0 ? "spot" : plain ? "plain" : detour ? "detour" : "none";
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_spot_unreached").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).Real("angle_deg", wantAngle * (180.0f / float(M_PI))).UInt("path_type", wantType)
        .Real("end_target_yd", wantEndYd).Bool("unsafe", wantUnsafe).Real("distance", me->GetExactDist(target))
        .Real("melee_range", me->GetMeleeRange(target)).Str("chosen", chosen)
        .Real("chosen_angle_deg", pick >= 0 ? spots[pick].Angle * (180.0f / float(M_PI)) : -1.0f)
        .UInt("chosen_path_type", pickType).Real("chosen_end_target_yd", pickEndYd).UInt("tested", tested)
        .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("target_x", target->GetPositionX())
        .Real("target_y", target->GetPositionY()).Real("detour_x", detour ? detourSpot.GetPositionX() : 0.0f)
        .Real("detour_y", detour ? detourSpot.GetPositionY() : 0.0f).Emit();
    _meleeFallback.Detour = pick < 0 && !plain && detour;
    if (_meleeFallback.Detour)
    {
        _meleeFallback.Target = target->GetGUID();
        _meleeFallback.TargetPos = target->GetPosition();
        _meleeFallback.DetourSpot = detourSpot;
        _meleeFallback.Plain = false;
        _meleeFallback.Angle = wantAngle;
        _meleeFallback.Tolerance = wantTolerance;
        return;
    }
    if (pick < 0 && !plain)
        return;

    _meleeFallback.Target = target->GetGUID();
    _meleeFallback.TargetPos = target->GetPosition();
    _meleeFallback.Plain = plain;
    if (plain)
        wantBehind = false;
    else
    {
        _meleeFallback.Angle = spots[pick].Angle;
        _meleeFallback.Tolerance = spots[pick].Tolerance;
        wantAngle = spots[pick].Angle;
        wantTolerance = spots[pick].Tolerance;
    }
}

bool BotAI::Swims(float x, float y, float z) const
{
    return (me->GetMap()->GetLiquidStatus(me->GetPhaseShift(), x, y, z, { }, nullptr, me->GetCollisionHeight()) & MAP_LIQUID_STATUS_SWIMMING) != 0;
}

void BotAI::NoteDryPlace()
{
    if (me->GetMap()->IsDungeon() && me->IsAlive() && !me->IsInWater() && !me->IsFalling() && !me->HasUnitState(UNIT_STATE_JUMPING))
        _dryPlace = me->GetWorldLocation();
}

bool BotAI::SwimBack()
{
    if (!me->IsInWater() || !me->GetMap()->IsDungeon() || _dryPlace.GetMapId() != me->GetMapId())
        return false;
    LiquidData water;
    if (!me->GetMap()->GetLiquidStatus(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), { }, &water, me->GetCollisionHeight()))
        return false;
    float const placeYd = me->GetExactDist2d(_dryPlace);
    if (!BotGapCloser::SwimsBack(true, placeYd, _dryPlace.GetPositionZ(), water.level))
        return false;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "swim_back").Real("place_yd", placeYd)
        .Real("rise_yd", _dryPlace.GetPositionZ() - me->GetPositionZ()).Real("over_water_yd", _dryPlace.GetPositionZ() - water.level).Emit();
    BotSteer::Forget(me->GetGUID());
    me->GetMotionMaster()->MovePoint(0, _dryPlace, false);
    return true;
}

bool BotAI::ChaseFallsShort(Unit* target)
{
    uint32 const now = getMSTime();
    if (target->GetGUID() == _chaseShortTarget && now < _chaseShortTestMs)
        return _chaseShort;
    if (target->GetGUID() != _chaseShortTarget)
        _chaseShortLogged = false;
    _chaseShortTarget = target->GetGUID();
    _chaseShortTestMs = now + 2000;

    PathGenerator path(me);
    bool const ok = path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false);
    G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
    float const gap = target->GetExactDist(end.x, end.y, end.z);
    uint32 const type = uint32(path.GetPathType());
    _chaseShort = (!ok || (type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH))) && gap > me->GetMeleeRange(target);
    if (_chaseShort && !_chaseShortLogged)
    {
        _chaseShortLogged = true;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "chase_short").Str("target", target->GetName())
            .UInt("entry", target->GetEntry()).UInt("path_type", type).UInt("polys", uint32(path.GetPolyLength()))
            .Real("end_gap", gap).Real("distance", me->GetExactDist(target)).Real("dz", target->GetPositionZ() - me->GetPositionZ()).Emit();
    }
    return _chaseShort;
}

bool BotAI::SpotInHarmfulLiquid(float x, float y, float z) const
{
    BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, x, y, z);
    return liquid.Contact && liquid.Harmful;
}

bool BotAI::StandsToHeal(Unit* target, bool inReach)
{
    bool const standing = _standsToHeal;
    _standsToHeal = false;
    Group const* const group = me->GetGroup();
    if (inReach || !group || !me->IsInCombat() || !IsMeleeHealer(me))
        return false;
    float const healRange = sBotRotationMgr->HealRange(me);
    if (me->GetExactDist(target) > healRange)
        return false;
    std::vector<BotHealerReach::Member> members;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == me->GetMap())
        {
            // Beyond the heals' reach the rules read the distance alone.
            float const yd = me->GetExactDist(member);
            members.push_back({ .Yd = yd, .Sees = member == me || (yd <= healRange && me->IsWithinLOSInMap(member)), .HealthPct = member->GetHealthPct() });
        }
    _standsToHeal = BotHealerReach::StandsToHeal(members, healRange, standing);
    if (_standsToHeal != standing)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", _standsToHeal ? "heal_stand" : "heal_stand_end").Str("target", target->GetName())
            .UInt("entry", target->GetEntry()).Real("distance", me->GetExactDist(target)).Emit();
    return _standsToHeal;
}

bool BotAI::StandsToHealOnTheWay(Player* puller, Player** goesTo)
{
    /// A cast and the walk out of the patrol's reach after it.
    constexpr float WAY_HEAL_PATROL_SEC = 6.0f;
    bool const standing = _standsOnTheWay;
    _standsOnTheWay = false;
    ObjectGuid const went = std::exchange(_goesOnTheWay, ObjectGuid::Empty);
    Group const* const group = me->GetGroup();
    if (!group || !puller || !me->IsInCombat() || !sBotRotationMgr->IsPartyHealer(me))
        return false;
    float const healRange = sBotRotationMgr->HealRange(me);
    auto const read = [this, puller, healRange](Player* member)
    {
        // Beyond the heals' reach the rules read the distance alone.
        float const yd = me->GetExactDist(member);
        BotHealerReach::Member entry{ .Yd = yd, .Sees = member == me || (yd <= healRange && me->IsWithinLOSInMap(member)), .HealthPct = member->GetHealthPct() };
        entry.Dying = BotHealerReach::Dies(sBotRotationMgr->AuraLossOf(member).LowestPct, entry.HealthPct, member != puller && member->IsInCombat(),
            entry.Sees && entry.Yd <= healRange);
        return entry;
    };
    std::vector<BotHealerReach::Member> members;
    std::vector<Player*> who;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != puller && member->IsInWorld() && member->IsAlive() && member->GetMap() == me->GetMap())
        {
            members.push_back(read(member));
            who.push_back(member);
        }
    BotHealerReach::Member const goesFirst = read(puller);
    if (int32 const index = BotHealerReach::GoesOnTheWay(members, goesFirst, healRange); index >= 0)
    {
        *goesTo = who[index];
        _goesOnTheWay = who[index]->GetGUID();
        if (_goesOnTheWay != went)
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "way_heal_go").Str("target", who[index]->GetName())
                .Real("distance", members[index].Yd).Emit();
        return true;
    }
    _standsOnTheWay = BotHealerReach::StandsOnTheWay(members, goesFirst, healRange, standing,
        BotPullApproachOrders::StandsForHealer(puller))
        // The place of a cast is not one a patrol nobody has pulled comes to: the healer walks on with its instants.
        && !BotWayOrders::PatrolComes(me, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.0f, WAY_HEAL_PATROL_SEC);
    if (_standsOnTheWay != standing)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", _standsOnTheWay ? "way_heal_stand" : "way_heal_stand_end")
            .Str("target", puller->GetName()).Real("distance", me->GetExactDist(puller)).Emit();
    return _standsOnTheWay;
}

bool BotAI::UpdateMeleeDrySpot(Unit* target, float wantRel, bool isTank)
{
    if (!sBotConfig->Avoid.Hazards || me->IsImmuneToEnvironmentalDamage() || me->GetTransport()
        || me->GetVehicle())
    {
        _meleeDry = MeleeDrySpot();
        return false;
    }

    uint32 const now = getMSTime();
    MotionMaster* const motion = me->GetMotionMaster();
    auto release = [&](char const* why)
    {
        if (!_meleeDry.Has)
            return;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_dry_release").Str("why", why)
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Emit();
        _meleeDry.Has = false;
        _meleeChaseGenerator = nullptr;     // the chase is installed again
    };
    auto hold = [&]()
    {
        if (me->GetExactDist2d(_meleeDry.X, _meleeDry.Y) > 1.0f)
            EncounterMoveTo(_meleeDry.X, _meleeDry.Y, _meleeDry.Z, "melee_dry_spot");
        else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
        _meleeChaseGenerator = nullptr;
        FaceForAction(me, target);
        return true;
    };

    // A hold of another target, or of a target that moved or turned since the pick, is tested again at once.
    if (_meleeDry.Has)
    {
        float turned = std::fabs(Position::NormalizeOrientation(target->GetOrientation() - _meleeDry.TargetPos.GetOrientation()));
        if (turned > float(M_PI))
            turned = 2.0f * float(M_PI) - turned;
        // An edge hold (the target out in the liquid, moving in it) is tested on its own cadence only.
        if (_meleeDry.Target != target->GetGUID()
            || (!_meleeDry.Edge && (target->GetExactDist2d(&_meleeDry.TargetPos) > 2.0f || turned > float(M_PI_4))))
        {
            _meleeDry.Has = false;
            _meleeDry.TestMs = 0;
        }
    }
    if (_meleeDry.Target != target->GetGUID())
        _meleeDry.TestMs = 0;
    if (now < _meleeDry.TestMs)
        return _meleeDry.Has ? hold() : false;
    _meleeDry.TestMs = now + (_meleeDry.Has ? 1000 : 250);

    BotSpotPicker picker(me);
    Map* const map = me->GetMap();
    float const tx = target->GetPositionX(), ty = target->GetPositionY(), tz = target->GetPositionZ();
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    float const meleeRange = me->GetMeleeRange(target);
    // The ground of a melee spot on \a bearing: the target's floor or one above it in reach (`MeleeGround`), else the floor
    // under a unit that hovers or flies over it.
    auto ground = [&](float radius, float bearing, float& x, float& y, float& z)
    {
        if (picker.MeleeGround(target, radius, bearing, x, y, z))
            return true;
        x = tx + radius * std::cos(bearing);
        y = ty + radius * std::sin(bearing);
        z = map->GetHeight(me->GetPhaseShift(), x, y, tz + 2.0f, true, 50.0f);
        return std::isfinite(z) && z > INVALID_HEIGHT;
    };

    // The spot the chase takes: melee reach on the wanted bearing.
    {
        float x, y, z;
        bool const wet = ground(reach, Position::NormalizeOrientation(target->GetOrientation() + wantRel), x, y, z)
            && SpotInHarmfulLiquid(x, y, z);
        if (!wet)
        {
            release("chase_spot_dry");
            return false;
        }
    }

    // A dry spot: no harmful liquid at it nor a yard round it, where the liquid's edge runs between cells.
    auto dry = [&](float x, float y, float z)
    {
        if (SpotInHarmfulLiquid(x, y, z))
            return false;
        for (uint32 k = 0; k < 4; ++k)
        {
            float const a = float(k) * float(M_PI) * 0.5f;
            if (SpotInHarmfulLiquid(x + std::cos(a), y + std::sin(a), z))
                return false;
        }
        return true;
    };
    // The front arc of a target a non-tank stands out of (its cleaves and parries), taken last.
    auto frontPenalty = [&](float x, float y)
    {
        if (isTank)
            return 0.0f;
        float rel = std::fabs(Position::NormalizeOrientation(target->GetAbsoluteAngle(x, y) - target->GetOrientation()));
        if (rel > float(M_PI))
            rel = 2.0f * float(M_PI) - rel;
        return rel < float(M_PI_4) ? 30.0f : 0.0f;
    };

    struct Candidate
    {
        float X, Y, Z, Score;
        bool Current;
    };
    std::vector<Candidate> candidates;
    if (me->IsWithinMeleeRange(target) && dry(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()))
        candidates.push_back({ me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), frontPenalty(me->GetPositionX(), me->GetPositionY()), true });
    std::vector<float> radii = { reach };
    if (meleeRange - 1.0f > reach + 0.5f)
        radii.push_back(meleeRange - 1.0f);
    constexpr uint32 DRY_BEARINGS = 16;
    for (float r : radii)
        for (uint32 i = 0; i < DRY_BEARINGS; ++i)
        {
            float x, y, z;
            float const bearing = float(i) * 2.0f * float(M_PI) / float(DRY_BEARINGS);
            if (!ground(r, bearing, x, y, z) || target->GetExactDist(x, y, z) > meleeRange - 0.3f || !dry(x, y, z))
                continue;
            candidates.push_back({ x, y, z, me->GetExactDist2d(x, y) + frontPenalty(x, y), false });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Score < b.Score; });

    // The walk to a spot is complete, ends at it and does not dip into the liquid on the way.
    auto walkable = [&](float x, float y, float z)
    {
        PathGenerator path(me);
        if (!path.CalculatePath(x, y, z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty() || std::hypot(points.back().x - x, points.back().y - y) > 1.5f
            || path.GetPathLength() > me->GetExactDist2d(x, y) * 2.0f + 10.0f)
            return false;
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const& from = points[i - 1];
            G3D::Vector3 const& to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32((to - from).length()));
            for (uint32 step = 1; step <= steps; ++step)
            {
                G3D::Vector3 const at = from + (to - from) * (float(step) / float(steps));
                if (SpotInHarmfulLiquid(at.x, at.y, at.z))
                    return false;
            }
        }
        return true;
    };

    constexpr uint32 DRY_MAX_PATHS = 6;
    uint32 tried = 0;
    Candidate const* pick = nullptr;
    for (Candidate const& c : candidates)
    {
        if (c.Current || (picker.Sees(target, c.X, c.Y, c.Z) && !picker.InTeleportTrigger(c.X, c.Y, c.Z) && walkable(c.X, c.Y, c.Z)))
        {
            pick = &c;
            break;
        }
        if (!c.Current && ++tried >= DRY_MAX_PATHS)
            break;
    }

    bool edge = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    if (pick)
    {
        px = pick->X, py = pick->Y, pz = pick->Z;
    }
    else
    {
        // No dry spot in reach: the dry edge nearest the target when it is nearer the target than the bot and a short walk
        // away, else where the bot stands when that is dry. A target far out in the liquid is not walked after.
        constexpr float DRY_EDGE_MAX_WALK_YD = 15.0f;
        edge = true;
        float gz = map->GetHeight(me->GetPhaseShift(), tx, ty, tz + 2.0f, true, 50.0f);
        if (!std::isfinite(gz) || gz <= INVALID_HEIGHT)
            gz = tz;
        BotHazard::LiquidExit const exit = BotHazard::FindDryPointNear(me, tx, ty, gz);
        bool const herePlain = dry(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        if (exit.Found && me->GetExactDist(exit.X, exit.Y, exit.Z) <= DRY_EDGE_MAX_WALK_YD
            && (!herePlain || target->GetExactDist(exit.X, exit.Y, exit.Z) + 1.0f < me->GetExactDist(target)) && walkable(exit.X, exit.Y, exit.Z))
            px = exit.X, py = exit.Y, pz = exit.Z;
        else if (herePlain)
            px = me->GetPositionX(), py = me->GetPositionY(), pz = me->GetPositionZ();
        else
        {
            release("no_dry_spot");
            return false;
        }
    }

    bool const moved = !_meleeDry.Has || std::hypot(px - _meleeDry.X, py - _meleeDry.Y) > 1.0f || edge != _meleeDry.Edge;
    _meleeDry.Has = true;
    _meleeDry.Edge = edge;
    _meleeDry.Target = target->GetGUID();
    _meleeDry.TargetPos = target->GetPosition();
    _meleeDry.X = px;
    _meleeDry.Y = py;
    _meleeDry.Z = pz;
    if (moved && now >= _meleeDry.LogMs)
    {
        _meleeDry.LogMs = now + 2000;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", edge ? "melee_dry_edge" : "melee_dry_spot")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("want_deg", wantRel * (180.0f / float(M_PI))).Real("spot_x", px).Real("spot_y", py).Real("spot_z", pz)
            .Real("spot_target_yd", target->GetExactDist(px, py, pz)).Real("melee_range", meleeRange)
            .UInt("candidates", uint32(candidates.size())).UInt("paths", tried).Bool("tank", isTank).Emit();
    }

    // At the edge a melee damage dealer takes another enemy of the fight whose melee spot towards it is dry, at most once per
    // give-back window: a target the assist hands back within it (a raid mark) is fought from the edge.
    if (edge && !isTank && !IsMeleeHealer(me) && (!_meleeDryLeftUntilMs || now >= _meleeDryLeftUntilMs))
    {
        Unit* best = nullptr;
        float bestYd = 40.0f;
        auto consider = [&](Unit* unit)
        {
            if (!unit || unit == target || !unit->IsAlive() || !unit->IsInCombat() || !IsAssistTargetInReach(unit))
                return;
            float const yd = me->GetExactDist(unit);
            if (yd >= bestYd)
                return;
            float x, y, z;
            float const toward = unit->GetAbsoluteAngle(me);
            float const r = std::max(0.5f, unit->GetCombatReach() + me->GetCombatReach() * 0.5f);
            if (!picker.MeleeGround(unit, r, toward, x, y, z) || !dry(x, y, z))
                return;
            best = unit;
            bestYd = yd;
        };
        for (Unit* attacker : me->getAttackers())
            consider(attacker);
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        consider(member->GetVictim());
        if (best)
        {
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("target", best->GetName())
                .UInt("entry", best->GetEntry()).Str("reason", "dry_melee").Str("left", target->GetName()).Emit();
            _meleeDryLeft = target->GetGUID();
            _meleeDryLeftUntilMs = now + BOT_MELEE_DRY_GIVE_BACK_MS;
            _assistTarget = best->GetGUID();
            _assistTargetSinceMs = now;
            me->Attack(best, !StealthHoldsMelee(me, best));
            if (!me->IsInCombatWith(best))
                me->SetInCombatWith(best);
            _meleeDry = MeleeDrySpot();
            _meleeChaseGenerator = nullptr;
            return true;
        }
    }
    return hold();
}

void BotAI::UpdateCombatPosture(Unit* target, Player* anchor)
{
    MotionMaster* const motion = me->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;

    // A healer that fights in melee stands like the others while a jailer's strike runs.
    CombatPosture const posture = IsMeleeHealer(me) && me->GetMap()->IsDungeon() && BotPullApproachOrders::KeepsClearOf(me) ? CombatPosture::Healer
        : ResolveCombatPosture(me);

    // The band the posture holds. Melee is the game's own melee range and nothing
    // else: a fixed yardage is wrong for a big model (bots would park
    // ~5 yd out with a victim and no damage), and it needs no band because
    // `MoveChase`'s default range is that range.
    float minRange = 0.0f;
    float maxRange = 0.0f;

    bool const isTank = sBotLfgMgr->IsPartyTank(me);
    // The tank's count of its attackers standing in melee reach outside its front arc
    // (K of M on the posture line); -1 while the posture is not melee.
    int32 tankBehind = -1;
    uint32 tankAttackers = 0;

    // While the run's tank pulls a target out of an encounter boss's aggro radius by line of sight
    // (`TankSightPull`, BotTankOrdersSpot.cpp), every other member stands with it on the point out of the target's sight, so the
    // target walks out of the radius to whichever of them it is on.
    if (!isTank)
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        // The sight pull's point, the member's shelter spot while the party shelters from an instance hazard, or a spot
        // beside the tank while the member stands where an un-engaged patrol walks in soon.
        if (BotTankOrders::SightPullSpot(me, sx, sy, sz) || BotShelterOrders::MemberSpot(me, target, sx, sy, sz)
            || BotPatrolOrders::StandSpot(me, sx, sy, sz))
        {
            _meleeChaseGenerator = nullptr;
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (me->GetExactDist2d(sx, sy) > BotShelterPlan::ON_SPOT_YD)
            {
                if ((active != POINT_MOTION_TYPE || !me->isMoving()) && MayMove(MoveOwner::Stand, "posture_stand"))
                    motion->MovePoint(0, sx, sy, sz, true);
            }
            else
            {
                if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
                {
                    motion->MoveIdle();
                    me->StopMoving();
                }
                FaceForAction(me, target);
            }
            return;
        }
    }

    // The tank keeps the boss where it holds it.
    if (!isTank && UpdateThrowStand(target, posture))
        return;

    if (posture == CombatPosture::Melee)
    {
        uint32 const now = getMSTime();
        bool const inReach = me->IsWithinMeleeRange(target);

        if (isTank)
        {
            tankAttackers = uint32(me->getAttackers().size());
            tankBehind = int32(CountTankAttackersBehind());
        }

        // The tank's step back is a point move; the chase below would cancel it.
        bool const stepping = _tankStepActive
            && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        if (!stepping)
            _tankStepActive = false;

        // In a dungeon run the tank holds the fight at the spot it picked when the pull opened, and
        // does not chase a target standing where an un-engaged creature's aggro radius reaches.
        // A target whose point the hold refuses for an encounter boss's aggro radius is chased through the
        // melee gate (`tankGated`) once the spot's wait is over, the way a melee member's chase is.
        // A tank given a soak order walks into the impact before anything else places it.
        if (isTank && UpdateTankSoakOrder(target))
            return;
        // An encounter with a stand: the boss's tank holds it there, the other tank stands with the melee.
        if (!stepping && isTank && UpdateEncounterTankStand(target))
            return;
        // A melee member's target near an encounter's no-go disk: a spot round it outside the disk.
        if (!stepping && !isTank && UpdateEncounterMeleeRim(target))
            return;
        // A tank given a home order waits in reach of a still boss's home while the script holds the boss away.
        if (!stepping && isTank && UpdateTankHomeOrder())
            return;
        // An encounter with a cover rule and an arena: the tank holds the boss from the arena centre's side.
        if (!stepping && isTank && UpdateTankCoverHold(target))
            return;
        // A guide spot for the boss: the tank stands there and the boss follows.
        if (!stepping && isTank && UpdateTankAtOrder())
            return;
        // A pair stand order: the spot whose melee reaches both bosses.
        if (!stepping && UpdateEncounterPairStand(target))
            return;

        // A gathered pack's stand: the controller's stand lane chooses where the pack stacks and compacts it there.
        if (!stepping && isTank && BotPullApproachOrders::StandOwns(me))
            return;

        // A tank with two or more of its attackers behind it in melee reach steps off them before any held spot keeps it
        // there (a player dodges, parries and blocks nothing from behind: Unit::RollMeleeOutcomeAgainst), except while it
        // still draws a chained gather (the pull-walk orders move it).
        if (!stepping && isTank && tankBehind >= 2 && BotPullChainOrders::PullGatherPhase(me) != 1
            && TankStepBack(target, inReach, uint32(tankBehind), tankAttackers))
            return;

        bool tankGated = false;
        if (!stepping && isTank && BotTankOrders::TankHoldsSpot(me, target, &tankGated))
            return;

        if (!stepping && isTank && TankStepBack(target, inReach, uint32(tankBehind), tankAttackers))
            return;

        if (!stepping)
        {
            AbstractFollower* const chase = chasing
                ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
                : nullptr;

            // A melee damage dealer whose target is attacking someone else takes the spot
            // behind it (out of its parry/block arc and its frontal cleaves). `AbstractFollower`
            // does not expose a chase's angle, so the angle state of the chase this branch last
            // installed - and that chase itself - are remembered: a chase someone else installed,
            // or one of another target, is not ours and is replaced; ours is never re-issued
            // while it holds (`MoveChase` restarts the generator).
            Unit* const targetVictim = target->GetVictim();
            bool wantBehind = !isTank && targetVictim && targetVictim != me
                && sBotConfig->Combat.MeleeBehind;
            bool const ownChase = chase && chase->GetTarget() == target
                && static_cast<MovementGenerator const*>(_meleeChaseGenerator)
                    == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            bool const installedBehind = ownChase && _meleeChaseBehind;
            bool const stuck = me->IsStopped() && now >= _nextMeleeChaseRetryMs;

            // In an instance with a live party healer the angle is the first spot at melee reach that
            // sees the healer (behind first, never in the front arc; `PickMeleeDpsAngle`); elsewhere behind.
            float wantAngle = float(M_PI);
            float wantTolerance = BOT_MELEE_BEHIND_TOLERANCE;
            if (wantBehind)
            {
                PickMeleeDpsAngle(target, wantAngle, wantTolerance);
                TurnToPack(target, wantAngle, wantTolerance);
            }
            else
            {
                _dpsSpot = DpsSpot();
                _packSpot = PackSpot();
            }
            // An add at the arena's rim or past it is fought from the centre's side: the floor may end behind it.
            if (float inward = 0.0f; !isTank && BotEncounter::PriorityAddPastRim(me, target, inward))
            {
                wantBehind = true;
                wantAngle = Position::NormalizeOrientation(inward - target->GetOrientation());
                wantTolerance = float(M_PI) / 3.0f;
            }
            // A melee damage dealer in reach whose spot behind the target lies in the ground hazard it just stepped out of
            // keeps its spot: the walk back behind went into the hazard again and the escape out of it, a cycle of moves
            // the casts waited on.
            constexpr uint32 GroundHazardRecentMs = 6000;
            if (wantBehind && inReach && _lastGroundHazard.Ms && getMSTimeDiff(_lastGroundHazard.Ms, now) < GroundHazardRecentMs)
            {
                float const behind = target->GetOrientation() + wantAngle;
                float const reachYd = target->GetCombatReach() + 1.0f;
                float const spotX = target->GetPositionX() + std::cos(behind) * reachYd;
                float const spotY = target->GetPositionY() + std::sin(behind) * reachYd;
                if (std::hypot(spotX - _lastGroundHazard.X, spotY - _lastGroundHazard.Y) < _lastGroundHazard.Radius + 1.0f)
                {
                    wantBehind = false;
                    if (!_lastGroundHazard.Noted)
                    {
                        _lastGroundHazard.Noted = true;
                        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "behind_in_hazard").Str("target", target->GetName())
                            .UInt("entry", target->GetEntry()).Real("radius", _lastGroundHazard.Radius)
                            .Real("off_facing_deg", AngleOffDeg(target->GetAbsoluteAngle(me), target->GetOrientation())).Emit();
                    }
                }
            }
            // In a dungeon run a melee damage dealer's spot round its target stays out of the lasting ground areas there
            // (area triggers, persistent area auras, announced impacts: Rotten Ground in a stacked pack) and out of the
            // reaches and cast areas of the creatures a data row names (an Echo of Nalorakk by the boss): a spot in one is
            // turned round the target to the free one with the shortest walk, off the target's front unless the target
            // fights this bot; creatures bar no walk, so one past the target or in the middle of the pack counts like any other.
            // The combat hazard escape walks the bot out of an area it stands in; this keeps the chase from walking it back in.
            bool groundTurn = false;
            bool groundFar = false;
            if (!isTank && me->GetMap()->IsDungeon())
            {
                std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
                struct Ground { float X, Y, Radius; bool Creature; };
                std::vector<Ground> grounds;
                for (BotHazard::Hazard const& hazard : hazards)
                {
                    bool const rowCreature = hazard.IsDataRow() && !hazard.HasPoint && hazard.Source != target;
                    if (!hazard.Source || hazard.Frontal || (!hazard.HasPoint && hazard.Source->ToUnit() && !rowCreature))
                        continue;
                    float cx = 0.0f;
                    float cy = 0.0f;
                    BotHazard::GetCentre(hazard, cx, cy);
                    // Past the distance the hazard escape starts at, so the chase's end does not start one.
                    grounds.push_back({ cx, cy, hazard.Radius + me->GetCombatReach()
                        + (rowCreature ? hazard.SourceReach() + BotHazard::COMBAT_TRIGGER_MARGIN + 0.5f : 0.0f), rowCreature });
                }
                // The walk to a spot that a wandering creature or a pending impact would meet is as good as a spot in its reach.
                // One that stays about where it is the walk goes round (`UpdateMeleeGroundWalk`).
                std::vector<BotHazard::Hazard> const passing = inReach ? std::vector<BotHazard::Hazard>() : BotHazard::WithoutStayers(hazards);
                bool const wanderers = std::any_of(passing.begin(), passing.end(),
                    [](BotHazard::Hazard const& hazard) { return hazard.Wanders || hazard.StrikesAtMs; });
                if (!grounds.empty())
                {
                    // The chase's own stand (contact) first, then the edge of melee reach (a stacked pack's grounds cover
                    // the ring next to it).
                    float const contactYd = target->GetCombatReach() + me->GetCombatReach() + CONTACT_DISTANCE;
                    float const farYd = std::max(contactYd, me->GetMeleeRange(target) - 0.75f);
                    float reachYd = _meleeChaseFar ? farYd : contactYd;
                    float marginYd = BotHazard::EDGE_MARGIN;
                    auto const inGround = [&](float x, float y)
                    {
                        for (Ground const& ground : grounds)
                            if (std::hypot(x - ground.X, y - ground.Y) < ground.Radius + (ground.Creature ? 0.0f : marginYd))
                                return true;
                        return false;
                    };
                    auto const spotInGround = [&](float rel)
                    {
                        float const abs = target->GetOrientation() + rel;
                        float const spotX = target->GetPositionX() + std::cos(abs) * reachYd;
                        float const spotY = target->GetPositionY() + std::sin(abs) * reachYd;
                        return inGround(spotX, spotY) || (wanderers && BotHazard::WalkMeetsWanderer(me, passing, spotX, spotY, target));
                    };
                    float const from = wantBehind ? wantAngle : target->GetRelativeAngle(me);
                    // A walk to a target that fights another member ends at a spot too, wherever that lies.
                    bool const bySpot = wantBehind || wanderers || (!inReach && targetVictim != me);
                    if (bySpot)
                        marginYd = BotHazard::CLOSE_RELEASE_MARGIN;
                    bool const stuckIn = bySpot ? spotInGround(from) : inGround(me->GetPositionX(), me->GetPositionY());
                    if (stuckIn)
                    {
                        bool const frontOkay = targetVictim == me;
                        float found = 0.0f;
                        bool any = false;
                        bool far = false;
                        float foundYd = 0.0f;
                        // The edge of melee reach is left by the target's next step: the place next to it may be this much farther away.
                        constexpr float FAR_RING_COST_YD = 2.0f;
                        // The place the chase goes to now stays until another is this much nearer.
                        constexpr float KEEP_YD = 1.0f;
                        std::vector<BotGroundWalk::Disk> touches;
                        for (Ground const& ground : grounds)
                            if (ground.Creature)
                                touches.push_back({ ground.X, ground.Y, ground.Radius });
                        auto const consider = [&](float rel, bool farRing, bool front, float keepYd)
                        {
                            float const offFront = std::min(rel, 2.0f * float(M_PI) - rel);
                            if (!front && !frontOkay && offFront < float(M_PI) / 3.0f)
                                return;
                            reachYd = farRing ? farYd : contactYd;
                            float const spotX = target->GetPositionX() + std::cos(target->GetOrientation() + rel) * reachYd;
                            float const spotY = target->GetPositionY() + std::sin(target->GetOrientation() + rel) * reachYd;
                            // A creature that strikes at a touch is passed only where every place lies behind one.
                            constexpr float TOUCH_COST_YD = 1000.0f;
                            float const yd = me->GetExactDist2d(spotX, spotY) + (farRing ? FAR_RING_COST_YD : 0.0f) - keepYd
                                + (BotGroundWalk::InsideYards(me->GetPositionX(), me->GetPositionY(), spotX, spotY, touches) > 0.0f ? TOUCH_COST_YD : 0.0f);
                            if ((any && yd >= foundYd) || spotInGround(rel))
                                return;
                            any = true;
                            found = rel;
                            foundYd = yd;
                            far = farRing;
                        };
                        // A spot well off every area first: the chase's tolerance and the target's own steps would carry a closer one in.
                        for (float const offYd : { BotHazard::CLOSE_RELEASE_MARGIN, BotHazard::EDGE_MARGIN })
                            for (bool const front : { false, true })
                            {
                                if (any)
                                    break;
                                marginYd = offYd;
                                if (installedBehind)
                                    consider(Position::NormalizeOrientation(_meleeChaseAngle), _meleeChaseFar, front, KEEP_YD);
                                for (bool const farRing : { false, true })
                                    for (uint32 step = 0; step < 18; ++step)
                                        consider(Position::NormalizeOrientation(from + float(step) * float(M_PI) / 9.0f), farRing, front, 0.0f);
                            }
                        reachYd = far ? farYd : contactYd;
                        if (any)
                        {
                            groundTurn = !(installedBehind && std::fabs(_meleeChaseAngle - found) < 0.01f && _meleeChaseFar == far);
                            groundFar = far;
                            wantBehind = true;
                            wantAngle = found;
                            wantTolerance = float(M_PI) / 18.0f;
                            if (groundTurn && getMSTimeDiff(_meleeGroundTurnLogMs, now) >= 1000)
                            {
                                _meleeGroundTurnLogMs = now ? now : 1;
                                BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "ground_turn").Str("target", target->GetName())
                                    .UInt("entry", target->GetEntry()).UInt("grounds", uint32(grounds.size()))
                                    .Real("from_deg", from * 180.0f / float(M_PI)).Real("to_deg", found * 180.0f / float(M_PI))
                                    .Real("ring_yd", reachYd).Real("walk_yd", me->GetExactDist2d(target->GetPositionX() + std::cos(target->GetOrientation() + found) * reachYd,
                                        target->GetPositionY() + std::sin(target->GetOrientation() + found) * reachYd)).Bool("in_reach", inReach).Emit();
                            }
                        }
                        else if (!inReach && !inGround(me->GetPositionX(), me->GetPositionY()) && (WaitsForOrdered(target) || SetAsideTarget(target, "ground_ring")))
                        {
                            // Every spot at the target lies in an area the escape would take the bot out of again: it stays on the target its
                            // order names for a moment (`WaitsForOrdered`), then strikes another creature in its reach from where it stands
                            // (`SetAsideTarget`).
                            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                            if ((active == CHASE_MOTION_TYPE || (_meleeGroundWalkMs && active == POINT_MOTION_TYPE)) && MayMove(MoveOwner::Assist, "posture_chase"))
                            {
                                motion->MoveIdle();
                                me->StopMoving();
                                _meleeChaseGenerator = nullptr;
                                _meleeGroundWalkMs = 0;
                            }
                            return;
                        }
                        else if (wanderers && !inGround(me->GetPositionX(), me->GetPositionY()))
                        {
                            // Every spot at the target lies past a wandering creature: the bot waits where it stands until it has gone by.
                            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                            // The chase, or its leg round the ground areas (`UpdateMeleeGroundWalk`), would walk on into it.
                            if ((active == CHASE_MOTION_TYPE || (_meleeGroundWalkMs && active == POINT_MOTION_TYPE)) && MayMove(MoveOwner::Assist, "posture_chase"))
                            {
                                motion->MoveIdle();
                                me->StopMoving();
                                _meleeChaseGenerator = nullptr;
                                _meleeGroundWalkMs = 0;
                            }
                            if (getMSTimeDiff(_meleeGroundTurnLogMs, now) >= 1000)
                            {
                                _meleeGroundTurnLogMs = now ? now : 1;
                                BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "wander_wait").Str("target", target->GetName())
                                    .UInt("entry", target->GetEntry()).Real("target_yd", me->GetExactDist2d(target)).Emit();
                            }
                            return;
                        }
                    }
                }
            }
            // A spot the navmesh does not reach from here (`MeleeReachFallback`) is replaced by the reachable spot it picked
            // while the target stands where it stood at the pick.
            if (_meleeFallback.Target != target->GetGUID() || target->GetExactDist2d(&_meleeFallback.TargetPos) > 3.0f)
            {
                _meleeFallback.Target.Clear();
                _meleeFallback.Detour = false;
            }
            else if (_meleeFallback.Detour)
            {
                // Every spot the navmesh reaches lies across the no-go disk: the walk goes round it to that spot until a
                // spot is reached without crossing (re-tested every two seconds) or the bot is in reach.
                if (inReach)
                    _meleeFallback.Detour = false;
                else
                {
                    if (now >= _meleeFallback.TestMs)
                    {
                        _meleeFallback.TestMs = now + 2000;
                        float testAngle = wantAngle;
                        float testTolerance = wantTolerance;
                        bool testBehind = true;
                        MeleeReachFallback(target, testAngle, testTolerance, testBehind);
                    }
                    if (_meleeFallback.Detour)
                    {
                        EncounterMoveTo(_meleeFallback.DetourSpot.GetPositionX(), _meleeFallback.DetourSpot.GetPositionY(),
                            _meleeFallback.DetourSpot.GetPositionZ(), "melee_detour");
                        return;
                    }
                }
            }
            if (_meleeFallback.Target == target->GetGUID() && !_meleeFallback.Detour && wantBehind)
            {
                if (_meleeFallback.Plain)
                    wantBehind = false;
                else
                {
                    wantAngle = _meleeFallback.Angle;
                    wantTolerance = _meleeFallback.Tolerance;
                }
            }
            // The tank at its stand lets a creature that runs at it come: a walk out to it ends the stand away from the party, with the rest of the pack
            // still on its way. One that stops to cast is gone to.
            Unit const* const tanked = target->GetVictim();
            bool const comes = isTank && !inReach && target->IsCreature() && BotPullChainOrders::PullGatherPhase(me) == 2
                && BotStandOpener::WaitsForCreature(tanked == me, target->isMoving() && !target->HasUnitState(UNIT_STATE_CASTING), me->GetExactDist2d(target), me->GetMeleeRange(target));
            if (comes || StandsToHeal(target, inReach))
            {
                MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                if ((active == CHASE_MOTION_TYPE || (_meleeGroundWalkMs && active == POINT_MOTION_TYPE)) && MayMove(MoveOwner::Assist, "posture_chase"))
                {
                    motion->MoveIdle();
                    me->StopMoving();
                    _meleeChaseGenerator = nullptr;
                    _meleeGroundWalkMs = 0;
                }
                return;
            }
            // In a dungeon run a non-tank's chase point keeps out of un-engaged aggro radii. So do
            // the ends of the chase's moves and the spot it stands on; a refusal hands the bot's movement for this target
            // to the gate (a tested spot at melee reach, a step out, or a stand: `MeleeGateHolds`).
            if ((!isTank || tankGated) && MeleeGateHolds(target, wantBehind ? wantAngle : target->GetRelativeAngle(me)))
                return;

            // A chase whose spot lies in a liquid that hurts the bot takes the nearest dry spot in reach instead; the liquid
            // step-out would take the bot back out of it, and the chase in again.
            if (UpdateMeleeDrySpot(target, wantBehind ? wantAngle : target->GetRelativeAngle(me), isTank))
                return;

            // A chase whose navmesh path ends short of the target (Shadowfang Keep's loft over the upper hallway:
            // the walk down is INCOMPLETE and its end is the loft) takes the nav link that joins the two floors, the way the
            // follow does: the hop from a mouth, else the walk to the near mouth of the link whose far side reaches the
            // target. A hop then owns the movement (UpdateInstanceParty returns on IsCrossing before the assist); a held
            // approach is driven from here every tick, ahead of the chase it replaces. ChaseFallsShort is cached 2 s, the
            // crossing's mouth gate and re-probe and the approach's probe cadence bound the rest.
            if (!inReach && ChaseFallsShort(target)
                && (BotCrossOrders::TryCross(me, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase")
                    || (_chaseApproachHeld = BotCrossOrders::TryApproach(me, target->GetPositionX(), target->GetPositionY(),
                        target->GetPositionZ(), "chase", target->GetGUID()))))
            {
                _meleeChaseGenerator = nullptr;
                return;
            }
            if (_chaseApproachHeld)
            {
                _chaseApproachHeld = false;
                BotCrossOrders::ReleaseChaseApproach(me, inReach ? "in_reach" : "chase_reaches");
            }
            // A walk to the victim of 10 yd or more spends a ready gap closer, leap or speed spell on the way
            // (`UseWalkAbility`); a charge or leap lands the bot at the victim and the chase goes on from there.
            if (!inReach && std::max(me->GetExactDist2d(target) - target->GetCombatReach(), SplineLeftYd(me)) >= 10.0f
                && MayMove(MoveOwner::Assist, "posture_chase"))
                UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase", false, target);
            // The chase waits outside an area about to strike on its way (`WalkMeetsImpact`: where the walk has it when the area lands).
            if (!inReach)
            {
                float const bearing = wantBehind ? target->GetOrientation() + wantAngle : target->GetAbsoluteAngle(me);
                float const yd = std::max(0.0f, me->GetMeleeRange(target) - 0.75f);
                if (BotHazard::StepMeetsStrike(me, target->GetPositionX() + std::cos(bearing) * yd, target->GetPositionY() + std::sin(bearing) * yd))
                {
                    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                    if ((active == CHASE_MOTION_TYPE || (_meleeGroundWalkMs && active == POINT_MOTION_TYPE)) && MayMove(MoveOwner::Assist, "posture_chase"))
                    {
                        motion->MoveIdle();
                        me->StopMoving();
                        _meleeChaseGenerator = nullptr;
                        _meleeGroundWalkMs = 0;
                    }
                    return;
                }
            }
            // Behind the target, or at a drier spot, no strike is worth a walk through what strikes at a touch: in reach the bot stays.
            if (inReach && wantBehind && BotGroundWalk::KeepsPlace(inReach, isTank, TouchYardsTo(target, target->GetOrientation() + wantAngle)))
            {
                MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                if ((active == CHASE_MOTION_TYPE || (_meleeGroundWalkMs && active == POINT_MOTION_TYPE)) && MayMove(MoveOwner::Assist, "posture_chase"))
                {
                    motion->MoveIdle();
                    me->StopMoving();
                    _meleeChaseGenerator = nullptr;
                    _meleeGroundWalkMs = 0;
                }
                if (getMSTimeDiff(_meleeGroundTurnLogMs, now) >= 1000)
                {
                    _meleeGroundTurnLogMs = now ? now : 1;
                    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "touch_stay").Str("target", target->GetName())
                        .UInt("entry", target->GetEntry()).Real("target_yd", me->GetExactDist2d(target)).Emit();
                }
                return;
            }
            // The way to the spot goes round the lasting ground areas on it: the chase walks a straight line.
            if ((!inReach || (wantBehind && !ChaseAngle(wantAngle, wantTolerance).IsAngleOkay(target->GetRelativeAngle(me))))
                && MayMove(MoveOwner::Assist, "posture_chase")
                && UpdateMeleeGroundWalk(target, wantBehind ? target->GetOrientation() + wantAngle : target->GetAbsoluteAngle(me)))
            {
                _meleeChaseGenerator = nullptr;
                return;
            }
            _meleeGroundWalkMs = 0;
            // The installed angled chase stands out of melee reach: its spot may be off the navmesh or its path may end short
            // (the behind spot of an Echo of Jawae at the floor's edge), so the chase computes no move and the bot casts from
            // where it stands. Another spot round the target that the navmesh reaches is taken instead.
            if (wantBehind && installedBehind && stuck && !inReach && std::fabs(_meleeChaseAngle - wantAngle) < 0.01f
                && now >= _meleeFallback.TestMs)
            {
                _meleeFallback.TestMs = now + 2000;
                MeleeReachFallback(target, wantAngle, wantTolerance, wantBehind);
            }
            bool const installedAngle = installedBehind && std::fabs(_meleeChaseAngle - wantAngle) < 0.01f;

            bool issue = false;
            if (wantBehind)
            {
                bool const behindOkay = ChaseAngle(wantAngle, wantTolerance)
                    .IsAngleOkay(target->GetRelativeAngle(me));
                issue = (!installedAngle && (now >= _nextMeleeChaseRetryMs || groundTurn))
                    || (installedAngle && stuck && (!inReach || !behindOkay));
            }
            else
            {
                // The target turned on the bot (or the key is off, or this is the tank): the plain
                // melee chase, which a mutual chase would have reduced the angled one to anyway.
                issue = installedBehind
                    || (!inReach && (!chase || chase->GetTarget() != target || stuck));
            }

            if (issue)
            {
                // An installed chase may be motionless after its spline is rejected,
                // and a chase of the *previous* assist target must not hold this one
                // at a distance. Retry at most every two seconds while stuck.
                // A chase whose navmesh path ends short of the target (a tank on a ledge over its enemy, the corridor down longer than the
                // 74-polygon search) is steered along the wider search's way instead.
                bool const steered = !MayMove(MoveOwner::Assist, "posture_chase") || BotSteer::SteerBeyondHorizon(me, target, "chase");
                if (!steered && !inReach && ChaseFallsShort(target) && SwimBack())
                    _meleeChaseGenerator = nullptr;
                else if (!steered && !inReach && ChaseFallsShort(target))
                    BotSteer::MoveTo(me, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase_short", nullptr, 5.0f);
                else if (!steered)
                {
                    if (wantBehind)
                    {
                        if (!installedBehind)
                            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "take_spot_behind").Str("target", target->GetName())
                                .UInt("entry", target->GetEntry()).Str("victim", targetVictim ? targetVictim->GetName() : std::string("none")).Emit();
                        if (groundFar)
                        {
                            float const far = std::max(0.0f, me->GetMeleeRange(target) - 0.75f - me->GetCombatReach() - target->GetCombatReach());
                            motion->MoveChase(target, ChaseRange(std::max(0.0f, far - 1.0f), far), ChaseAngle(wantAngle, wantTolerance));
                        }
                        else
                            motion->MoveChase(target, {}, ChaseAngle(wantAngle, wantTolerance));
                    }
                    else
                        motion->MoveChase(target);
                    _meleeChaseFar = wantBehind && groundFar;
                    _meleeChaseGenerator = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
                    _meleeChaseBehind = wantBehind;
                    _meleeChaseAngle = wantAngle;
                }
                _nextMeleeChaseRetryMs = now + 2000;
            }
        }
    }
    else
    {
        // The healer stands no further out than it can heal from (the same heal reach the heal target gate
        // measures against); a ranged damage dealer no further than its spells reach.
        maxRange = PostureReach(me, posture);
        minRange = maxRange * BOT_COMBAT_BAND_MIN;

        // In an instance, in a group, a ranged damage dealer or the healer stands where it is while it
        // sees and reaches the units it has to, and moves only when it lost one (`UpdateStandSpot`): no band, no
        // spot re-picked on the fight's moves.
        // A ranged damage dealer or the ranged healer whose casts at the target an interference cloud refuses
        // stands in the cloud with it (`UpdateInterferenceClose`) instead of at its band, stand spot or healer spot.
        if ((posture == CombatPosture::Ranged || posture == CombatPosture::Healer) && UpdateInterferenceClose(target))
            maxRange = minRange = 0.0f;
        else if (UpdateStandSpot(target, posture))
            maxRange = minRange = 0.0f;
        // Elsewhere the party healer stands at a spot anchored on the party's tank, not on the enemy
        // band. No anchor or no spot leaves the band below in charge.
        else if (posture == CombatPosture::Healer && UpdateHealerSpot(target))
            maxRange = minRange = 0.0f;
        else
        {
            // Its own bearing on the party's arc, re-centred on the *enemy*: that is
            // what spreads a party, and reusing the slot keeps the fight the same shape
            // as the march. The tolerance is `ChaseAngle`'s own quarter turn - a slot's
            // 0.026 rad is tight enough to be worth fighting for around a moving enemy,
            // which is a twitch rather than a formation.
            FollowSlot const slot = ResolveFollowSlot(me, anchor);
            ChaseAngle const bearing(slot.Angle, float(M_PI_4));

            float const range = me->GetDistance(target);

            // The band is a spot the bot can cast from. `ChaseMovementGenerator` places the band by
            // distance and angle only and re-reads it only when the target moves, so a spot behind a wall
            // or down a stair (the Shadowfang Keep entrance: the healer at 24.7 yd, every heal and damage
            // row refused SPELL_FAILED_LINE_OF_SIGHT for the whole pull) is kept for as long as the tank
            // holds the mob still. Out of line of sight, the bot walks the path towards the target to the
            // first point that sees it; that point's distance is then the band's near edge for this target.
            if (target->GetGUID() != _bandLosTarget)
            {
                _bandLosTarget = target->GetGUID();
                _bandLosMinRange = 0.0f;
            }
            // Only inside the band's far edge: a bot further out is the approach chase's (below), and a walk
            // back from a graveyard is not a stand.
            if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING) && range <= maxRange && getMSTime() >= _nextBandLosMs
                && !me->IsWithinLOSInMap(target) && TakeBandLineOfSight(target, maxRange))
                return;
            if (_bandLosMinRange > 0.0f)
                minRange = std::min(minRange, _bandLosMinRange);

            // The band a chase generator holds is not re-read: the bot stops where the
            // band says, and when the enemy closes to melee the generator is still the
            // active one (`chasing` stays true), so a band that is only ever issued
            // while *not* chasing can never be re-established - a ranged bot whose mob
            // walks onto it stands in melee for the rest of the fight while its own
            // posture line says it fights from 24-30 yd (live: `Bot 'Hadrian' fights
            // 'Vicious Thug' from range (24.0-30.0 yd): 0.5 yd, threat 2646.9`, the
            // healer of a Stockade run eating a pack's melee). Too far is the
            // installed chase's own job; too close is re-issued, throttled.
            bool const tooClose = range < minRange;
            uint32 const nowMs = getMSTime();
            // A facing cast in progress keeps the bot strafing (or standing) with the target in
            // front; the band is re-issued once it ends.
            // Nor while a cast is in progress - a player's cast is broken by its own movement
            // (`Spell::update`, SPELL_FAILED_INTERRUPTED), so a re-issue on every too-close tick started
            // and cancelled Mind Blast 24 times in one 20 s pull; the band re-issues once the cast ends.
            if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING)
                && ((tooClose && (!chasing || nowMs >= _nextBandRetryMs)) || (range > maxRange && !chasing)))
            {
                if (MayMove(MoveOwner::Assist, "posture_band") && !BotSteer::SteerBeyondHorizon(me, target, "chase"))
                {
                    // An approach to the band's far edge of 10 yd or more spends a ready teleport or speed spell on the way.
                    if (range > maxRange + 10.0f)
                        UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase_band", false, target);
                    motion->MoveChase(target, ChaseRange(minRange, maxRange), bearing);
                }
                _nextBandRetryMs = nowMs + BOT_COMBAT_BAND_RETRY_MS;
            }
        }
    }

    // Say where it stands, on a change of posture and then every
    // `BOT_COMBAT_POSTURE_RELOG_MS`: the live report is a question about *position*
    // ("tanks need to be in melee range ... to be effective in gaining and
    // maintaining threat"), and neither the movement generator's state nor a chase
    // order answers it. The threat read is on the same line, so "its threat
    // abilities land" is measurable from the log too.
    uint32 const now = getMSTime();
    uint8 const postureKey = uint8(posture);

    // Where the bot stands off the target's facing - the core's own reading of the two
    // positions (`GetRelativeAngle`, 0..2pi), folded to 0..180 degrees.
    float relative = target->GetRelativeAngle(me);
    if (relative > float(M_PI))
        relative = 2.0f * float(M_PI) - relative;
    float const offFacingDeg = relative * (180.0f / float(M_PI));

    // A change of the reported geometry re-states the line early: a melee bot crossing the
    // target's flank, a tank's count of attackers behind it.
    int32 const geometryKey = posture != CombatPosture::Melee ? -1
        : (tankBehind >= 0 ? tankBehind : (offFacingDeg >= 90.0f ? 1 : 0));
    bool const geometryChanged = _combatPostureLogged == postureKey && geometryKey != _combatPostureGeometry
        && getMSTimeDiff(_combatPostureLogMs, now) >= BOT_COMBAT_POSTURE_GEOMETRY_RELOG_MS;
    if (_combatPostureLogged == postureKey && !geometryChanged
        && getMSTimeDiff(_combatPostureLogMs, now) < BOT_COMBAT_POSTURE_RELOG_MS)
        return;

    _combatPostureLogged = postureKey;
    _combatPostureLogMs = now;
    _combatPostureGeometry = geometryKey;

    float const range = me->GetDistance(target);
    float const threat = ThreatManager::CanHaveThreatList(target) ? target->GetThreatManager().GetThreat(me) : 0.0f;

    if (posture == CombatPosture::Melee && tankBehind >= 0)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", range).Real("melee_reach", me->GetMeleeRange(target)).Real("threat", threat).Real("off_facing_deg", offFacingDeg)
            .Int("behind", tankBehind).Int("attackers", tankAttackers).Emit();
    else if (posture == CombatPosture::Melee)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", range).Real("melee_reach", me->GetMeleeRange(target)).Real("threat", threat).Real("off_facing_deg", offFacingDeg).Emit();

    // The raw positions behind the degrees and the count, so a reader can recompute them
    // from coordinates instead of trusting the line (no console command reads a creature's position).
    if (posture == CombatPosture::Melee)
    {
        std::string attackers;
        if (tankBehind >= 0)
            for (Unit const* attacker : me->getAttackers())
                attackers += Trinity::StringFormat(" '{}' {} ({:.2f}, {:.2f}) {}{};", attacker->GetName(),
                    attacker->GetGUID().GetCounter(), attacker->GetPositionX(), attacker->GetPositionY(),
                    attacker->IsWithinMeleeRange(me) ? "in reach" : "out of reach",
                    me->HasInArc(float(M_PI), attacker) ? ", in front" : ", behind");
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "geometry").Real("x", me->GetPositionX()).Real("y", me->GetPositionY())
            .Real("facing", me->GetOrientation()).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter())
            .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY()).Real("target_facing", target->GetOrientation())
            .Str("victim", target->GetVictim() ? target->GetVictim()->GetName() : std::string("none")).Str("attackers", attackers).Emit();
    }
    else
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "ranged").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("min_yd", minRange).Real("max_yd", maxRange).Real("distance", range).Real("threat", threat).Emit();
}

uint32 BotAI::CountTankAttackersBehind() const
{
    uint32 behind = 0;
    for (Unit const* attacker : me->getAttackers())
        if (attacker->IsAlive() && attacker->IsWithinMeleeRange(me) && !me->HasInArc(float(M_PI), attacker))
            ++behind;
    return behind;
}

bool BotAI::TankStepBack(Unit* target, bool inReach, uint32 behind, uint32 attackers)
{
    // NPCBots `AdjustTankingPosition`: a tank holding two or more attackers, one of them in melee
    // reach outside its front arc, backs straight off its facing so they all come round in front.
    if (attackers < 2 || behind == 0 || !inReach || me->IsNonMeleeSpellCast(false))
        return false;

    // A tank that cannot walk (rooted, stunned, confused) or sits on a vehicle would get a point
    // move it cannot carry out, and that point move holds the melee chase off while it lasts.
    if (me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED) || me->GetVehicle())
        return false;

    uint32 const now = getMSTime();
    if (now < _nextTankStepMs)
        return false;

    if (!sBotConfig->Combat.TankFrontArc)
        return false;

    _nextTankStepMs = now + urand(BOT_TANK_STEP_MIN_MS, BOT_TANK_STEP_MAX_MS);

    float const x0 = me->GetPositionX();
    float const y0 = me->GetPositionY();
    float const z0 = me->GetPositionZ();
    float floor0 = me->GetFloorZ();
    if (!(floor0 > INVALID_HEIGHT))
        floor0 = z0;

    // The attackers the step plays for: those within reach of closing on the tank in a few seconds.
    std::vector<Unit const*> pack;
    for (Unit const* attacker : me->getAttackers())
        if (attacker->IsAlive() && me->GetExactDist2d(attacker) <= BOT_TANK_STEP_PACK_YD)
            pack.push_back(attacker);
    // A tank standing at (px, py) facing its target as far as the swing arc allows, scored over its recent cone and line
    // abilities and the pack in its front half (each of the pack counted as an attacker in reach: it closes on the
    // spot), `BotPackFacing::Best`; that facing, and how many of the pack lie in its front half.
    std::vector<BotPackFacing::Shape> const shapes = PackShapes();
    auto const frontFrom = [&](float px, float py, float& facing, float& score)
    {
        std::vector<BotPackFacing::Enemy> enemies;
        enemies.reserve(pack.size());
        for (Unit const* attacker : pack)
            enemies.push_back({ std::atan2(attacker->GetPositionY() - py, attacker->GetPositionX() - px),
                std::hypot(attacker->GetPositionX() - px, attacker->GetPositionY() - py), attacker->GetCombatReach(), true });
        float const targetBearing = std::atan2(target->GetPositionY() - py, target->GetPositionX() - px);
        facing = Position::NormalizeOrientation(BotPackFacing::Best(targetBearing, float(M_PI) / 3.0f - 0.1f, targetBearing,
            enemies, shapes, 1.0f, score));
        return BotPackFacing::MeleeInFront(facing, enemies);
    };

    // A pack on two sides of the tank (the creatures it brought behind it, those already fighting at the stand in front)
    // keeps some behind it at any facing; the step is the point round the tank, of BOT_TANK_STEP_DIRECTIONS bearings,
    // that scores best, with the swing arc still on the target. The step waits for a point that gains at least
    // BOT_TANK_STEP_GAIN (two attackers brought in front, or their worth in cone and line strikes).
    float hereFacing = 0.0f;
    float hereScore = 0.0f;
    uint32 const hereFront = frontFrom(x0, y0, hereFacing, hereScore);
    float const stepYd = std::max(target->GetCombatReach(), BOT_TANK_STEP_MIN_YD);
    bool found = false;
    uint32 bestFront = hereFront;
    float bestScore = hereScore + BOT_TANK_STEP_GAIN;
    float x = x0, y = y0, z = z0, face = hereFacing;
    uint32 ledgeRefused = 0;
    uint32 aggroRefused = 0;
    uint32 liquidRefused = 0;
    for (uint32 i = 0; i < BOT_TANK_STEP_DIRECTIONS; ++i)
    {
        float const bearing = me->GetOrientation() + float(M_PI) + 2.0f * float(M_PI) * float(i) / float(BOT_TANK_STEP_DIRECTIONS);
        float cx = x0 + stepYd * std::cos(bearing);
        float cy = y0 + stepYd * std::sin(bearing);
        float cz = z0;
        float candidateFacing = 0.0f;
        float candidateScore = 0.0f;
        uint32 const front = frontFrom(cx, cy, candidateFacing, candidateScore);
        if (candidateScore <= bestScore - 1e-4f || !me->IsWithinLOS(cx, cy, cz))
            continue;
        // The step stays on the floor the tank stands on; a bearing whose point resolves more than a step-up off it (off a
        // ledge, onto the floor below) is refused like one out of sight.
        me->UpdateAllowedPositionZ(cx, cy, cz);
        if (std::fabs(cz - floor0) > BotSteer::SURFACE_STEP_UP_YD)
        {
            ++ledgeRefused;
            continue;
        }
        // A step into an un-engaged creature's aggro radius is refused like one off a ledge.
        if (!BotTankOrders::TankMoveAllowed(me, cx, cy, cz, "step_back"))
        {
            ++aggroRefused;
            continue;
        }
        // So is a step into a liquid that hurts the tank: the liquid step-out walks it back at once.
        if (!me->IsImmuneToEnvironmentalDamage() && SpotInHarmfulLiquid(cx, cy, cz))
        {
            ++liquidRefused;
            continue;
        }
        if (BotFloor::StepRefused(me, cx, cy, cz))
        {
            ++ledgeRefused;
            continue;
        }
        found = true;
        bestFront = front;
        bestScore = candidateScore + 1e-3f;  // a later bearing replaces it only with a higher score
        x = cx;
        y = cy;
        z = cz;
        face = candidateFacing;
    }

    if (!found)
        return false;

    // It faces the pack from the new spot, its target inside the swing arc (a point move turns a unit along its path).
    {
        float dx = x, dy = y, dz = z;
        BotEncounter::DetourFor(me, dx, dy, dz);
        if (MayMove(MoveOwner::Stand, "tank_step_back"))
            me->GetMotionMaster()->MovePoint(0, dx, dy, dz, true, face);
    }
    _tankStepActive = true;

    // Diagnostic only: the point's x/y/z after UpdateAllowedPositionZ and the z it started from.
    BotEvent("Combat", "spacing", "step_back").Bot(me).Str("what", "step").Str("target", target->GetName()).UInt("entry", target->GetEntry())
        .Int("outside_arc", behind).Int("attackers", attackers).Real("step_yd", stepYd).UInt("pack", pack.size()).UInt("front_before", hereFront).UInt("front_after", bestFront).Real("score_before", hereScore).Real("score_after", bestScore).UInt("shapes", uint32(shapes.size()))
        .Real("dest_x", x).Real("dest_y", y).Real("dest_z", z).Real("z0", z0).UInt("ledge_refused", ledgeRefused).UInt("aggro_refused", aggroRefused).UInt("liquid_refused", liquidRefused).Emit();
    return true;
}
