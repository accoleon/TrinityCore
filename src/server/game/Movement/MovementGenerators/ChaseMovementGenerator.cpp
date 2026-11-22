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

#include "ChaseMovementGenerator.h"
#include "BotEventLog.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "G3DPosition.hpp"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "Unit.h"

static bool HasLostTarget(Unit* owner, Unit* target)
{
    return owner->GetVictim() != target;
}

static bool IsMutualChase(Unit* owner, Unit* target)
{
    if (target->GetMotionMaster()->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE)
        return false;

    if (ChaseMovementGenerator* movement = dynamic_cast<ChaseMovementGenerator*>(target->GetMotionMaster()->GetCurrentMovementGenerator()))
        return movement->GetTarget() == owner;

    return false;
}

static bool PositionOkay(Unit* owner, Unit* target, Optional<float> minDistance, Optional<float> maxDistance, Optional<ChaseAngle> angle)
{
    if (minDistance && owner->IsInDist(target, *minDistance))
        return false;
    if (maxDistance && !owner->IsInDist(target, *maxDistance))
        return false;
    if (angle && !angle->IsAngleOkay(target->GetRelativeAngle(owner)))
        return false;
    if (!owner->IsWithinLOSInMap(target))
        return false;
    return true;
}

static void DoMovementInform(Unit* owner, Unit* target)
{
    if (owner->GetTypeId() != TYPEID_UNIT)
        return;

    if (CreatureAI* AI = owner->ToCreature()->AI())
        AI->MovementInform(CHASE_MOTION_TYPE, target->GetGUID().GetCounter());
}

ChaseMovementGenerator::ChaseMovementGenerator(Unit *target, Optional<ChaseRange> range, Optional<ChaseAngle> angle) : AbstractFollower(ASSERT_NOTNULL(target)), _range(range),
    _angle(angle), _rangeCheckTimer(RANGE_CHECK_INTERVAL)
{
    Priority = MOTION_PRIORITY_NORMAL;
    Flags = MOVEMENTGENERATOR_FLAG_INITIALIZATION_PENDING;
    BaseUnitState = UNIT_STATE_CHASE;
}
ChaseMovementGenerator::~ChaseMovementGenerator() = default;

bool ChaseMovementGenerator::Initialize(Unit* /*owner*/)
{
    RemoveFlag(MOVEMENTGENERATOR_FLAG_INITIALIZATION_PENDING | MOVEMENTGENERATOR_FLAG_DEACTIVATED);
    AddFlag(MOVEMENTGENERATOR_FLAG_INITIALIZED | MOVEMENTGENERATOR_FLAG_INFORM_ENABLED);

    _path = nullptr;
    _lastTargetPosition.reset();
    ResetShortPath(0.0f);
    return true;
}

bool ChaseMovementGenerator::Reset(Unit* owner)
{
    RemoveFlag(MOVEMENTGENERATOR_FLAG_DEACTIVATED);

    return Initialize(owner);
}

bool ChaseMovementGenerator::Update(Unit* owner, uint32 diff)
{
    // owner might be dead or gone (can we even get nullptr here?)
    if (!owner || !owner->IsAlive())
        return false;

    // our target might have gone away
    Unit* const target = GetTarget();
    if (!target || !target->IsInWorld())
        return false;

    // the owner might be unable to move (rooted or casting), or we have lost the target, pause movement
    if (owner->HasUnitState(UNIT_STATE_NOT_MOVE) || owner->IsMovementPreventedByCasting() || HasLostTarget(owner, target))
    {
        owner->StopMoving();
        _lastTargetPosition.reset();
        if (Creature* cOwner = owner->ToCreature())
            cOwner->SetCannotReachTarget(false);
        return true;
    }

    bool const mutualChase = IsMutualChase(owner, target);
    float const hitboxSum = owner->GetCombatReach() + target->GetCombatReach();
    float minRange = _range ? _range->MinRange + hitboxSum : CONTACT_DISTANCE;
    float minTarget = (_range ? _range->MinTolerance : 0.0f) + hitboxSum;
    float maxRange = _range ? _range->MaxRange + hitboxSum : owner->GetMeleeRange(target); // melee range already includes hitboxes
    float maxTarget = _range ? _range->MaxTolerance + hitboxSum : CONTACT_DISTANCE + hitboxSum;
    Optional<ChaseAngle> angle = mutualChase ? Optional<ChaseAngle>() : _angle;

    if (Creature* cOwner = owner->ToCreature())
        if (cOwner->IsIgnoringChaseRange())
            minRange = minTarget = maxRange = maxTarget = 0.0f;

    // Item 1160: a creature on a short path (it ends before the victim) that stands out of reach without closing in.
    bool stalled = false;
    if (Creature* cOwner = owner->ToCreature(); cOwner && _shortPath)
    {
        float const dist = owner->GetExactDist(target);
        bool const inReach = owner->IsWithinMeleeRange(target) || PositionOkay(owner, target, {}, maxRange, {});
        bool const standing = !owner->HasUnitState(UNIT_STATE_CHASE_MOVE) || owner->movespline->Finalized();
        if (inReach || dist < _shortBestDist - SHORT_PATH_PROGRESS_YD)
        {
            _shortStallMs = 0;
            _shortBestDist = dist;
        }
        else if (standing)
            _shortStallMs += diff;
        stalled = _shortStallMs >= SHORT_PATH_STALL_MS;
        if (stalled)
        {
            cOwner->SetCannotReachTarget(true);
            if (!_shortReported)
            {
                _shortReported = true;
                if (Player const* bot = BotDoorRows::AsBot(target))
                    BotDoorRows::Unreachable(bot, cOwner, _shortPathType, _shortDoorSpawn, dist, _shortStallMs);
            }
        }
    }

    // periodically check if we're already in the expected range...
    _rangeCheckTimer.Update(diff);
    if (_rangeCheckTimer.Passed())
    {
        _rangeCheckTimer.Reset(RANGE_CHECK_INTERVAL);
        if (HasFlag(MOVEMENTGENERATOR_FLAG_INFORM_ENABLED) && PositionOkay(owner, target, _movingTowards ? Optional<float>() : minTarget, _movingTowards ? maxTarget : Optional<float>(), angle))
        {
            RemoveFlag(MOVEMENTGENERATOR_FLAG_INFORM_ENABLED);
            _path = nullptr;
            if (Creature* cOwner = owner->ToCreature())
                cOwner->SetCannotReachTarget(false);
            ResetShortPath(owner->GetExactDist(target));
            owner->StopMoving();
            owner->SetInFront(target);
            DoMovementInform(owner, target);
            return true;
        }
    }

    // if we're done moving, we want to clean up
    if (owner->HasUnitState(UNIT_STATE_CHASE_MOVE) && owner->movespline->Finalized())
    {
        RemoveFlag(MOVEMENTGENERATOR_FLAG_INFORM_ENABLED);
        _path = nullptr;
        if (Creature* cOwner = owner->ToCreature())
            cOwner->SetCannotReachTarget(stalled);
        owner->ClearUnitState(UNIT_STATE_CHASE_MOVE);
        owner->SetInFront(target);
        DoMovementInform(owner, target);
    }

    // if the target moved, we have to consider whether to adjust
    if (!_lastTargetPosition || target->GetPosition() != _lastTargetPosition.value() || mutualChase != _mutualChase)
    {
        _lastTargetPosition = target->GetPosition();
        _mutualChase = mutualChase;
        if (owner->HasUnitState(UNIT_STATE_CHASE_MOVE) || !PositionOkay(owner, target, minRange, maxRange, angle))
        {
            Creature* const cOwner = owner->ToCreature();
            // can we get to the target?
            if (cOwner && !target->isInAccessiblePlaceFor(cOwner))
            {
                cOwner->SetCannotReachTarget(true);
                cOwner->StopMoving();
                _path = nullptr;
                return true;
            }

            // figure out which way we want to move
            bool const moveToward = !owner->IsInDist(target, maxRange);

            // A player bot holding a facing cast (UNIT_STATE_FOCUSING while casting: `BotAI`'s facing
            // hold) never backs away from its target with it; its AI replaces the move with a strafe.
            // The focus its combat facing controller holds outside a cast leaves the chase alone.
            if (!moveToward && owner->GetTypeId() == TYPEID_PLAYER && owner->HasUnitState(UNIT_STATE_FOCUSING)
                && owner->HasUnitState(UNIT_STATE_CASTING))
            {
                owner->StopMoving();
                return true;
            }

            // make a new path if we have to...
            if (!_path || moveToward != _movingTowards)
                _path = std::make_unique<PathGenerator>(owner);

            float x, y, z;
            bool shortenPath;
            // if we want to move toward the target and there's no fixed angle...
            if (moveToward && !angle)
            {
                // ...we'll pathfind to the center, then shorten the path
                target->GetPosition(x, y, z);
                shortenPath = true;
            }
            else
            {
                // otherwise, we fall back to nearpoint finding
                target->GetNearPoint(owner, x, y, z, (moveToward ? maxTarget : minTarget) - hitboxSum, angle ? target->ToAbsoluteAngle(angle->RelativeAngle) : target->GetAbsoluteAngle(owner));
                shortenPath = false;
            }

            if (owner->IsHovering())
                owner->UpdateAllowedPositionZ(x, y, z);

            bool success = _path->CalculatePath(x, y, z, owner->CanFly());
            // Item 1160: a closed door cut the path (PathGenerator::CutAtClosedDoor): INCOMPLETE walks up to the door,
            // NOPATH (standing at it) is the cannot-reach below, as against a wall. A creature's cut is a row on the bot it chases.
            if (success && cOwner && _path->GetDoorCut().Cut)
                if (Player const* bot = BotDoorRows::AsBot(target))
                {
                    PathGenerator::DoorCut const& cut = _path->GetDoorCut();
                    BotDoorRows::Cut(bot, owner, "chase", cut.DoorSpawnId, cut.DoorEntry, cut.Point.x, cut.Point.y, cut.Point.z, uint32(_path->GetPathType()));
                }
            if (success && cOwner && _path->GetDoorAround().DoorSpawnId)
                if (Player const* bot = BotDoorRows::AsBot(target))
                {
                    G3D::Vector3 const& end = _path->GetActualEndPosition();
                    BotDoorRows::Around(bot, owner, "chase", _path->GetDoorAround().DoorSpawnId, _path->GetDoorAround().DoorEntry,
                        uint32(_path->GetPathType()), end.x, end.y, end.z);
                }
            if (!success || (_path->GetPathType() & (PATHFIND_NOPATH /* | PATHFIND_INCOMPLETE*/)))
            {
                if (cOwner)
                {
                    cOwner->SetCannotReachTarget(true);
                    // Item 1160: no path to its victim (a closed door, or none on the navmesh): the evade follows
                    // CREATURE_NOPATH_EVADE_TIME later; the victim bot gets the row once per chase.
                    if (!_shortReported)
                        if (Player const* bot = BotDoorRows::AsBot(target))
                        {
                            _shortReported = true;
                            BotDoorRows::Unreachable(bot, cOwner, success ? uint32(_path->GetPathType()) : 0u,
                                _path->GetDoorCut().Cut ? _path->GetDoorCut().DoorSpawnId : 0, owner->GetExactDist(target), 0);
                        }
                }
                owner->StopMoving();
                return true;
            }

            if (shortenPath)
                _path->ShortenPathUntilDist(PositionToVector3(target->GetPosition()), maxTarget);

            // Item 1160: a path that ends short of the victim is watched for a stall; a full one clears the watch.
            if (cOwner)
            {
                bool const shortPath = (_path->GetPathType() & PATHFIND_INCOMPLETE) || _path->GetDoorCut().Cut;
                if (!shortPath)
                    ResetShortPath(owner->GetExactDist(target));
                else if (!_shortPath)
                {
                    ResetShortPath(owner->GetExactDist(target));
                    _shortPath = true;
                }
                if (shortPath)
                {
                    _shortPathType = uint32(_path->GetPathType());
                    _shortDoorSpawn = _path->GetDoorCut().Cut ? _path->GetDoorCut().DoorSpawnId : 0;
                }
                cOwner->SetCannotReachTarget(stalled && shortPath);
            }

            bool walk = false;
            if (cOwner && !cOwner->IsPet())
            {
                switch (cOwner->GetMovementTemplate().GetChase())
                {
                    case CreatureChaseMovementType::CanWalk:
                        walk = owner->IsWalking();
                        break;
                    case CreatureChaseMovementType::AlwaysWalk:
                        walk = true;
                        break;
                    default:
                        break;
                }
            }

            // Item 1160 (diagnostic, no behaviour): a chase path of (or on) a bot that rises above its mover, or a target above
            // it - the requested point, its source, the path's end and polygons.
            if (Player const* bot = BotDoorRows::AsBot(owner) ? BotDoorRows::AsBot(owner) : (cOwner ? BotDoorRows::AsBot(target) : nullptr))
            {
                Movement::PointsArray const& pts = _path->GetPath();
                float maxZ = -100000.0f;
                uint32 maxI = 0;
                for (uint32 i = 0; i < pts.size(); ++i)
                    if (pts[i].z > maxZ)
                    {
                        maxZ = pts[i].z;
                        maxI = i;
                    }
                float const oz = owner->GetPositionZ();
                if (maxZ > oz + 1.5f || target->GetPositionZ() > oz + 1.5f || z > oz + 1.5f)
                {
                    G3D::Vector3 const& end = _path->GetActualEndPosition();
                    BotEvent("Movement", "chase", "lift").Bot(bot).Str("mover", owner == bot ? "bot" : "creature").Str("mover_name", owner->GetName())
                        .UInt("mover_entry", owner->GetEntry()).Real("ox", owner->GetPositionX()).Real("oy", owner->GetPositionY()).Real("oz", oz)
                        .Str("target", target->GetName()).UInt("target_entry", target->GetEntry())
                        .Real("tx", target->GetPositionX()).Real("ty", target->GetPositionY()).Real("tz", target->GetPositionZ())
                        .Real("dx", x).Real("dy", y).Real("dz", z).Str("dest", shortenPath ? "center" : "near_point").Bool("angle", bool(angle))
                        .Bool("toward", moveToward).UInt("path_type", uint32(_path->GetPathType())).UInt("points", pts.size())
                        .Real("max_z", maxZ).UInt("max_i", maxI).Real("max_x", pts.empty() ? 0.0f : pts[maxI].x).Real("max_y", pts.empty() ? 0.0f : pts[maxI].y)
                        .Real("end_x", end.x).Real("end_y", end.y).Real("end_z", end.z).Str("poly", _path->DescribePolyDiag()).Emit();
                }
            }

            owner->AddUnitState(UNIT_STATE_CHASE_MOVE);
            AddFlag(MOVEMENTGENERATOR_FLAG_INFORM_ENABLED);

            Movement::MoveSplineInit init(owner);
            init.MovebyPath(_path->GetPath());
            init.SetWalk(walk);
            init.SetFacing(target);
            init.Launch();
        }
    }

    // and then, finally, we're done for the tick
    return true;
}

void ChaseMovementGenerator::ResetShortPath(float dist)
{
    _shortPath = false;
    _shortPathType = 0;
    _shortDoorSpawn = 0;
    _shortStallMs = 0;
    _shortBestDist = dist;
    _shortReported = false;
}

void ChaseMovementGenerator::Deactivate(Unit* owner)
{
    AddFlag(MOVEMENTGENERATOR_FLAG_DEACTIVATED);
    RemoveFlag(MOVEMENTGENERATOR_FLAG_TRANSITORY | MOVEMENTGENERATOR_FLAG_INFORM_ENABLED);
    owner->ClearUnitState(UNIT_STATE_CHASE_MOVE);
    if (Creature* cOwner = owner->ToCreature())
        cOwner->SetCannotReachTarget(false);
}

void ChaseMovementGenerator::Finalize(Unit* owner, bool active, bool/* movementInform*/)
{
    AddFlag(MOVEMENTGENERATOR_FLAG_FINALIZED);
    if (active)
    {
        owner->ClearUnitState(UNIT_STATE_CHASE_MOVE);
        if (Creature* cOwner = owner->ToCreature())
            cOwner->SetCannotReachTarget(false);
    }
}
