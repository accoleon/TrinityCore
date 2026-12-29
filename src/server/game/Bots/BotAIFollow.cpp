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
#include "BotCarryOrders.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotEventLog.h"
#include "BotGroundWalk.h"
#include "BotGroupEvent.h"
#include "BotHazardMgr.h"
#include "BotLfgMgr.h"
#include "BotPullerOrders.h"
#include "BotRotationMgr.h"
#include "BotWakeGate.h"

namespace
{
    constexpr uint32 BOT_FOLLOW_GATE_MAX_TESTS = 16;
    constexpr uint32 BOT_FOLLOW_RESUME_RELOG_MS = 3000;

    /// A following bot standing farther than `Bot.Follow.Distance` plus this from its anchor, out of combat,
    /// re-issues its follow (at most every `BOT_FOLLOW_REPATH_MS`): the follow generator paths again only when its
    /// target moves, and the dungeon walk's party hold keeps the anchor still until that follower has closed up.
    constexpr float BOT_FOLLOW_REPATH_SLACK_YARDS = 6.0f;
    constexpr uint32 BOT_FOLLOW_REPATH_MS = 2000;
    /// After this many re-issued follows without the bot moving, it walks to the anchor's own position
    /// (BotSteer::MoveTo, "follow_unstick") and then follows again.
    constexpr uint32 BOT_FOLLOW_UNSTICK_NUDGES = 2;
    constexpr uint32 BOT_FOLLOW_UNSTICK_MS = 8000;
    /// A follower's stop point in an instance (`BotAI::UpdateStopFollow`). The stop is re-tested this often ...
    constexpr uint32 BOT_STOP_TEST_MS = 250;
    /// ... a follow layer that did not run for this long (a fight, a hop, a hazard) starts afresh: the follower first
    /// tests the spot it stands on.
    constexpr uint32 BOT_STOP_RESUME_MS = 1500;
    /// The band round the anchor (2D, from its position): a stop is picked at `Bot.Follow.Distance` + BOT_STOP_WANT_YD
    /// plus a random 0 .. BOT_STOP_WANT_SPREAD_YD along the anchor's trail, no nearer than `Bot.Follow.Distance` +
    /// BOT_STOP_NEAR_YD, and fails when the anchor stands more than `Bot.Follow.Distance` + BOT_STOP_FAR_YD from it (a
    /// spot the follower already stands on: + BOT_STOP_HERE_FAR_YD). The relaxed pass (no candidate passed) reaches
    /// BOT_STOP_RELAXED_FAR_YD, and the keep tier BOT_STOP_KEEP_FAR_YD: a follower standing on such a stop can be farther
    /// from the anchor than the walk hold's tighter release radius (`BotAI::StandsOnFollowStop`).
    constexpr float BOT_STOP_NEAR_YD = 1.0f;
    constexpr float BOT_STOP_WANT_YD = 2.5f;
    constexpr float BOT_STOP_WANT_SPREAD_YD = 1.5f;
    constexpr float BOT_STOP_FAR_YD = 7.0f;
    constexpr float BOT_STOP_HERE_FAR_YD = 5.0f;
    constexpr float BOT_STOP_RELAXED_FAR_YD = 7.5f;
    /// A follower with no passing candidate keeps its own spot within this (plus `Bot.Follow.Distance`) when it
    /// sees the anchor; a stop the raycast pulled back is judged against the near edge less a trail step, never below
    /// BOT_STOP_CLIPPED_NEAR_MIN_YD; a stop in a use link's mouth lies within this fraction of the link's radius.
    constexpr float BOT_STOP_KEEP_FAR_YD = 10.0f;
    constexpr float BOT_STOP_CLIPPED_NEAR_MIN_YD = 1.5f;
    constexpr float BOT_STOP_MOUTH_FRACTION = 0.8f;
    /// The random offset of a candidate round its trail point: a bearing and BOT_STOP_JITTER_MIN_YD .. _MAX_YD.
    constexpr float BOT_STOP_JITTER_MIN_YD = 0.3f;
    constexpr float BOT_STOP_JITTER_MAX_YD = 1.0f;
    /// The follower is at its stop within this (2D).
    constexpr float BOT_STOP_ARRIVED_YD = 0.8f;
    /// Walks that ended short of a stop without moving the bot before the stop is dropped, and dropped stops in a row
    /// before the unstick walk to the anchor's own position.
    constexpr uint32 BOT_STOP_SHORT_WALKS = 2;
    constexpr uint32 BOT_STOP_UNREACHED_PICKS = 3;
    /// So many unsticks in a row, this near the same spot, and no walk of the follower gets anywhere (`BotAI::FollowWalksFail`).
    constexpr uint32 BOT_STOP_FAILED_UNSTICKS = 4;
    constexpr float BOT_STOP_FAILED_YD = 2.0f;
    /// The anchor's trail: one point every BOT_STOP_TRAIL_STEP_YD, the last BOT_STOP_TRAIL_POINTS; a jump of more than
    /// BOT_STOP_TRAIL_JUMP_YD (a teleport, a fight the follower did not watch) starts it again. Candidates are taken
    /// along it up to BOT_STOP_TRAIL_BACK_YD from the anchor.
    constexpr float BOT_STOP_TRAIL_STEP_YD = 1.5f;
    constexpr size_t BOT_STOP_TRAIL_POINTS = 40;
    constexpr float BOT_STOP_TRAIL_JUMP_YD = 15.0f;
    constexpr float BOT_STOP_TRAIL_BACK_YD = 16.0f;
    /// The run's next target is part of the sight test when it stands within this of the candidate and the anchor sees it.
    constexpr float BOT_STOP_NEXT_TARGET_YD = 40.0f;
    /// A `none` pick row at most this often.
    constexpr uint32 BOT_STOP_NONE_RELOG_MS = 5000;
    /// A stop is taken only when the follower's own path reaches it - the path's end lies within
    /// BOT_STOP_REACH_YD of it (3D); a follower already this close stands on it. At most BOT_STOP_REACH_PATHS pathfinds
    /// run per pick (the rest of the candidates count as `reach_cap`). A held stop's reach is re-tested every
    /// BOT_STOP_REACH_TEST_MS, or as soon as the follower's z moved more than BOT_STOP_REACH_STEP_Z_YD (a drop, a jump).
    constexpr float BOT_STOP_REACH_YD = 1.5f;
    constexpr uint32 BOT_STOP_REACH_PATHS = 6;
    constexpr uint32 BOT_STOP_REACH_TEST_MS = 2000;
    constexpr float BOT_STOP_REACH_STEP_Z_YD = 1.5f;
    /// A follower out of combat with no stop that passes and its path to the anchor cut (another floor) holds
    /// this long, asking for a nav-link crossing or approach every tick meanwhile, then is teleported to the anchor's position.
    constexpr uint32 BOT_STOP_CUT_HOLD_MS = 15000;
    /// The cut teleport is skipped while it cannot help - the follower still stands within this (3D) of both the
    /// anchor and the spot its last cut teleport put it on, or the anchor itself stands off the navmesh (its path is FARFROMPOLY_END, or no polygon within
    /// BotSteer::UNDERWORLD_POLY_YD of it): the follower keeps holding where it stands.
    constexpr float BOT_STOP_CUT_NEAR_YD = 5.0f;
    /// The stall of a follower's walk to its anchor (`BotAI::UpdateFollowStall`). Only a follower more than
    /// BOT_STALL_NEAR_YD from its goal is tracked. Within BOT_STALL_MS out of combat it must cut its distance to the goal
    /// by BOT_STALL_GAIN_YD or move BOT_STALL_MOVE_YD from where the window began: a walk round a corridor that winds away
    /// from the anchor first (the Den's south valley from the Hoardmonger respawn: 312 -> 530 yd straight-line while
    /// walking) moves, while a follower at a dead end or on a ledge above the anchor's trail (the Den's dream wing, 23 min,
    /// short legs that never descend) does neither. 30 s keeps the teleport inside the 60 s out-of-combat bound. A stalled
    /// follower asks for a nav-link approach first and is teleported BOT_STALL_LINK_ASK_MS later (past the approach's
    /// 2 s probe cadence) when none was taken. A jump of the anchor (a link crossing, a teleport) restarts the clock.
    constexpr float BOT_STALL_NEAR_YD = 30.0f;
    constexpr float BOT_STALL_GAIN_YD = 5.0f;
    constexpr float BOT_STALL_MOVE_YD = 20.0f;
    constexpr uint32 BOT_STALL_MS = 30000;
    constexpr uint32 BOT_STALL_LINK_ASK_MS = 2500;
    constexpr float BOT_STALL_ANCHOR_JUMP_YD = 15.0f;
    /// A stranded follower: its own path to the goal is NOPATH, or INCOMPLETE short of the polygon cap with its end more
    /// than BOT_STALL_NEAR_YD from the goal (a navmesh island it cannot walk off: a ledge a knockback threw it onto, a
    /// shelf above a drop whose links refused it). No walk of its own gets it nearer, so it is stuck after
    /// BOT_STALL_STRANDED_MS instead of BOT_STALL_MS, and its walking about on the island does not restart the window.
    /// The follow layer asks for a nav-link approach every probe while the anchor is far, so a link off the island
    /// is walked to within that window; the teleport is what is left when none is taken. The pathfinder is asked at most
    /// every BOT_STALL_STRANDED_PROBE_MS.
    constexpr uint32 BOT_STALL_STRANDED_MS = 12500;
    constexpr uint32 BOT_STALL_STRANDED_PROBE_MS = 1000;
    /// A held approach is dropped when the follower stands this near its anchor.
    constexpr float BOT_STALL_APPROACH_NEAR_ANCHOR_YD = 15.0f;

    /// The point \a s yards back along the polyline \a line (the anchor first); false past its end.
    bool PointAlong(std::vector<std::array<float, 3>> const& line, float s, float& x, float& y, float& z)
    {
        if (line.empty())
            return false;
        float walked = 0.0f;
        for (size_t i = 1; i < line.size(); ++i)
        {
            float const seg = std::hypot(line[i][0] - line[i - 1][0], line[i][1] - line[i - 1][1]);
            if (walked + seg >= s && seg > 0.0f)
            {
                float const f = (s - walked) / seg;
                x = line[i - 1][0] + (line[i][0] - line[i - 1][0]) * f;
                y = line[i - 1][1] + (line[i][1] - line[i - 1][1]) * f;
                z = line[i - 1][2] + (line[i][2] - line[i - 1][2]) * f;
                return true;
            }
            walked += seg;
        }
        return false;
    }
}


Player* BotAI::ResolvePartyAnchor()
{
    if (!sBotConfig->Follow.Enabled)
        return nullptr;

    Player* const anchor = ResolveFollowTarget();
    if (!anchor || anchor->GetMap() != me->GetMap())
        return nullptr;

    return anchor;
}

Player* BotAI::FollowPartyAnchor()
{
    Player* const anchor = ResolvePartyAnchor();
    if (!anchor)
    {
        StopFollow();
        return nullptr;
    }

    // The arc has one slot per follower, so it is only right for the party it was
    // measured against: a bot that started following before the rest of its group
    // was online (the auto-login pool brings bots in one at a time) would keep the
    // single point of a party of one. Re-derive the slot every tick and re-issue
    // the chase when it moved - a member joining or leaving moves every follower
    // behind it, and they walk to their new places.
    // The unstick walk (below) owns the movement until its spline ends or its time is up.
    uint32 const now = getMSTime();
    // The climb back's jump owns the movement until it lands or its time is up.
    if (_drop.UntilMs)
    {
        if (now < _drop.UntilMs && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE
            && !me->movespline->Finalized())
            return anchor;
        _drop.UntilMs = 0;
        float const ground = me->GetMap()->GetHeight(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(),
            me->GetPositionZ() + 2.0f, true, 10.0f);
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "climb_back");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("what", "landed").Str("anchor", anchor->GetName()).Real("to_x", _drop.ToX).Real("to_y", _drop.ToY).Real("to_z", _drop.ToZ)
            .Real("off_yd", me->GetExactDist(_drop.ToX, _drop.ToY, _drop.ToZ)).Real("ground_z", ground)
            .Real("anchor_dz", me->GetPositionZ() - anchor->GetPositionZ()).Emit();
    }
    if (_followUnstickUntilMs)
    {
        if (now < _followUnstickUntilMs && !me->IsInCombat()
            && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
            return anchor;
        _followUnstickUntilMs = 0;
    }

    // In an instance the follower stands on a stop point picked by tests along the anchor's walked trail
    // (`UpdateStopFollow`), not on the slot arc's point beside the anchor: the arc's point lay off the navmesh over a
    // hole in Den of Nalorakk while the tank turned a corner, and its follow path ended on a dead-end lobe. The stop's
    // tests include the follow gate's aggro radius (`MemberMoveAllowed`, kind `follow`).
    if (me->GetMap()->IsDungeon())
    {
        _followGateHeld = false;
        UpdateStopFollow(anchor, now);
        return anchor;
    }

    FollowSlot const slot = ResolveFollowSlot(me, anchor);

    // In a dungeon run the slot point keeps out of every un-engaged hostile's aggro radius.
    if (FollowGateHolds(anchor, slot.Angle))
        return anchor;

    bool const following = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;
    float const followDistance = sBotConfig->Follow.Distance;
    // A follow re-issued after another generator replaced it (the fight's chase, a step aside) is the
    // `resume` row: the walk back to the slot after a fight is a move like any other and is named.
    if (_followTarget != anchor->GetGUID())
        StartFollow(anchor, "start");
    else if (!following)
        StartFollow(anchor, "resume");
    else if (slot.Angle != _followSlotAngle)
        StartFollow(anchor, "slot");
    else if (!me->IsInCombat() && me->movespline->Finalized()
        && me->GetExactDist2d(anchor) > followDistance + BOT_FOLLOW_REPATH_SLACK_YARDS)
    {
        // `FollowMovementGenerator` paths again only when its target moves. A follower whose last path
        // ended short of the anchor (a fight's step-aside, a ledge, a path cut at a polygon edge) stands where it
        // stopped for as long as the anchor stands - and the anchor's walk now waits for it out of combat. The
        // standing follower re-issues its follow, at most every `BOT_FOLLOW_REPATH_MS`, so it paths from where it is.
        if (!_followRepathMs || getMSTimeDiff(_followRepathMs, now) >= BOT_FOLLOW_REPATH_MS)
        {
            // A re-issue that left the bot where the last one did counts toward the unstick; one that moved it resets it.
            bool const stood = _followNudges && std::hypot(me->GetPositionX() - _followNudgeX, me->GetPositionY() - _followNudgeY) < 0.5f;
            _followNudges = stood ? _followNudges + 1 : 1;
            _followNudgeX = me->GetPositionX();
            _followNudgeY = me->GetPositionY();
            _followRepathMs = now ? now : 1;

            if (_followNudges > BOT_FOLLOW_UNSTICK_NUDGES)
            {
                // The follow does not move it (a bot on an off-mesh step-aside spot): one row with what
                // the follow generator would path to - its slot point beside the anchor and the PathType from here -
                // then a walk to the anchor's own position, after which the follow is re-issued.
                float tx = 0.0f, ty = 0.0f, tz = 0.0f;
                anchor->GetNearPoint(me, tx, ty, tz, followDistance, anchor->ToAbsoluteAngle(_followSlotAngle));
                PathGenerator path(me);
                path.CalculatePath(tx, ty, tz, false);
                Group const* group = me->GetGroup();
                BotEvent ev("Group", "follow", "unstick");
                ev.Bot(me);
                GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
                ev.Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist(anchor)).UInt("nudges", _followNudges - 1)
                    .Real("slot_x", tx).Real("slot_y", ty).Real("slot_z", tz).UInt("slot_path_type", uint32(path.GetPathType()))
                    .Real("slot_path_end_x", path.GetActualEndPosition().x).Real("slot_path_end_y", path.GetActualEndPosition().y)
                    .Real("slot_path_end_z", path.GetActualEndPosition().z)
                    .Real("anchor_x", anchor->GetPositionX()).Real("anchor_y", anchor->GetPositionY()).Real("anchor_z", anchor->GetPositionZ())
                    .Emit();
                _followNudges = 0;
                _followUnstickUntilMs = now + BOT_FOLLOW_UNSTICK_MS;
                if (MayMove(MoveOwner::Follow, "follow_unstick"))
                    BotSteer::MoveTo(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow_unstick");
                return anchor;
            }
            StartFollow(anchor, "repath");
        }
    }
    else if (me->IsInCombat() || me->GetExactDist2d(anchor) <= followDistance + BOT_FOLLOW_REPATH_SLACK_YARDS)
        _followNudges = 0;  // a spline in flight between two re-issues does not reset the count: only being near does

    return anchor;
}

bool BotAI::FollowGateHolds(Player* anchor, float slotAngle)
{
    if (!me->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(me) || !BotWakeGate::InRunOnMap(me))
    {
        _followGateHeld = false;
        return false;
    }

    uint32 const now = getMSTime();
    if (now < _followGateNextMs)
        return _followGateHeld;
    _followGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

    // The point `FollowMovementGenerator` walks to: the follow distance plus both combat reaches from the anchor, on
    // the slot's bearing relative to the anchor's facing.
    float const distance = sBotConfig->Follow.Distance + me->GetCombatReach() + anchor->GetCombatReach();
    float const bearing = anchor->GetOrientation() + slotAngle;
    float const sx = anchor->GetPositionX() + std::cos(bearing) * distance;
    float const sy = anchor->GetPositionY() + std::sin(bearing) * distance;
    float const sz = anchor->GetPositionZ();
    if (BotWakeGate::MemberMoveAllowed(me, sx, sy, sz, "follow"))
    {
        if (_followGateHeld)
        {
            _followGateHeld = false;
            // The follow below is re-issued (the walk or stand this gate installed replaced it).
            me->GetMotionMaster()->Remove(POINT_MOTION_TYPE);
        }
        return false;
    }

    // Refused: the nearest point round the anchor, inside the party's gather radius, that is allowed, on the floor
    // and in the anchor's sight; with none, the bot stands where it is.
    struct Alt { float X, Y, Z, Off; };
    std::vector<Alt> alts;
    for (float radius : { 3.0f, 5.0f, 8.0f, 11.0f })
        for (uint32 i = 0; i < 12; ++i)
        {
            float const a = float(i) * float(2.0 * M_PI) / 12.0f;
            float const x = anchor->GetPositionX() + std::cos(a) * radius;
            float const y = anchor->GetPositionY() + std::sin(a) * radius;
            alts.push_back({ x, y, anchor->GetPositionZ(), std::hypot(x - sx, y - sy) + std::hypot(x - me->GetPositionX(), y - me->GetPositionY()) * 0.25f });
        }
    std::sort(alts.begin(), alts.end(), [](Alt const& l, Alt const& r) { return l.Off < r.Off; });
    bool found = false;
    Alt pick{};
    uint32 tested = 0;
    for (Alt const& alt : alts)
    {
        float const z = me->GetMap()->GetHeight(me->GetPhaseShift(), alt.X, alt.Y, alt.Z + 3.0f, true, 8.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - alt.Z) > 3.0f)
            continue;
        if (++tested > BOT_FOLLOW_GATE_MAX_TESTS)
            break;
        if (!anchor->IsWithinLOS(alt.X, alt.Y, z + 2.0f) || !BotWakeGate::MemberMoveAllowed(me, alt.X, alt.Y, z, "follow", 0.0f, false))
            continue;
        pick = { alt.X, alt.Y, z, alt.Off };
        found = true;
        break;
    }

    bool const wasHeld = _followGateHeld;
    _followGateHeld = true;
    MotionMaster* const motion = me->GetMotionMaster();
    if (me->HasUnitState(UNIT_STATE_FOLLOW))
        motion->Remove(FOLLOW_MOTION_TYPE);
    if (found)
    {
        if (me->GetExactDist2d(pick.X, pick.Y) > 1.5f && MayMove(MoveOwner::Follow, "follow_pick"))
            motion->MovePoint(0, pick.X, pick.Y, pick.Z);
    }
    else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
        || motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (!wasHeld)
        BotEvent("Group", "follow", "gate").Bot(me).Str("what", found ? "alternative" : "stand").Str("anchor", anchor->GetName())
            .Real("slot_x", sx).Real("slot_y", sy).Real("x", found ? pick.X : me->GetPositionX()).Real("y", found ? pick.Y : me->GetPositionY())
            .Real("anchor_yd", found ? anchor->GetExactDist2d(pick.X, pick.Y) : me->GetExactDist2d(anchor)).UInt("tested", tested).Emit();
    return true;
}

bool BotAI::SpotCrowded(Player const* me, float x, float y, float minYd, bool ownSpot)
{
    Group const* const group = me ? me->GetGroup() : nullptr;
    if (!group)
        return false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player const* const member = reference.GetSource();
        if (!member || member == me || !member->IsInWorld() || member->GetMap() != me->GetMap())
            continue;
        if (std::hypot(member->GetPositionX() - x, member->GetPositionY() - y) < minYd
            && (!ownSpot || member->GetGUID().GetCounter() < me->GetGUID().GetCounter()))
            return true;
        float cx = 0.0f, cy = 0.0f;
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
            if (ai->GetClaimedSpot(cx, cy) && std::hypot(cx - x, cy - y) < minYd
                && (!ownSpot || member->GetGUID().GetCounter() < me->GetGUID().GetCounter()))
                return true;
    }
    return false;
}

void BotAI::NoteAnchorTrail(Player* anchor)
{
    // A point in the air is no place to walk to.
    if (anchor->HasUnitState(UNIT_STATE_JUMPING))
        return;
    std::array<float, 3> const here{ anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ() };
    if (_anchorTrailOf != anchor->GetGUID())
    {
        _anchorTrail.clear();
        _anchorTrailOf = anchor->GetGUID();
    }
    if (!_anchorTrail.empty())
    {
        std::array<float, 3> const& last = _anchorTrail.back();
        float const step = std::hypot(here[0] - last[0], here[1] - last[1]);
        if (step > BOT_STOP_TRAIL_JUMP_YD || std::fabs(here[2] - last[2]) > BOT_STOP_TRAIL_JUMP_YD)
            _anchorTrail.clear();
        else if (step < BOT_STOP_TRAIL_STEP_YD)
            return;
    }
    _anchorTrail.push_back(here);
    while (_anchorTrail.size() > BOT_STOP_TRAIL_POINTS)
        _anchorTrail.pop_front();
}

bool BotAI::StopReached(float x, float y, float z, uint32& paths)
{
    if (me->GetExactDist(x, y, z) <= BOT_STOP_REACH_YD)
        return true;
    ++paths;
    PathGenerator path(me);
    path.CalculatePath(x, y, z, false);
    if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
        return false;
    G3D::Vector3 const& end = path.GetActualEndPosition();
    return std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z)) <= BOT_STOP_REACH_YD;
}

char const* BotAI::StopFails(Player* anchor, float x, float y, float z, float hi)
{
    if (std::hypot(anchor->GetPositionX() - x, anchor->GetPositionY() - y) > hi)
        return "band";
    if (std::fabs(anchor->GetPositionZ() - z) > BOT_STOP_Z_YD)
        return "z";
    if (_stopMouth.Has && std::hypot(x - _stopMouth.X, y - _stopMouth.Y) > _stopMouth.R)
        return "mouth";
    // The navmesh carries a straight walk from the anchor to it: a point over a hole or past a wall is not a stop.
    float rx = x, ry = y, rz = z;
    bool hit = false;
    if (BotSteer::MeshRay(me->GetMap(), me->GetPhaseShift(), anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(),
            rx, ry, rz, hit, 0.0f)
        && hit && std::hypot(rx - x, ry - y) > BOT_STOP_ARRIVED_YD)
        return "ray";
    // The sight test looks from the eye of a follower standing there: z is the navmesh polygon's height, the
    // follower stands on the ground the core's own position fix gives (`UpdateAllowedPositionZ`), the z the gather
    // test (`BotSteer::UnitsEyesMeet`) reads.
    float sz = z;
    me->UpdateAllowedPositionZ(x, y, sz);
    if (!BotEyesMeet(me->GetMap(), me->GetPhaseShift(), x, y, BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), x, y, sz, me->GetCollisionHeight()), anchor))
        return "sight";
    // A stop in a liquid that hurts the follower: the liquid step-out walks it back out, and the stop walks it in again.
    if (!me->IsImmuneToEnvironmentalDamage() && (SpotInHarmfulLiquid(x, y, z) || SpotInHarmfulLiquid(x, y, sz)))
        return "liquid";
    if (!BotWakeGate::MemberMoveAllowed(me, x, y, z, "follow", 0.0f, false))
        return "aggro";
    return nullptr;
}

bool BotAI::StandsOnFollowStop(ObjectGuid anchor, uint32 now) const
{
    if (!_following || _followTarget != anchor || !_stop.Has || !_stop.Arrived || !_stop.LastMs
        || getMSTimeDiff(_stop.LastMs, now) > BOT_STOP_RESUME_MS || !me->movespline->Finalized())
        return false;
    return std::hypot(me->GetPositionX() - _stop.X, me->GetPositionY() - _stop.Y) <= BOT_STOP_ARRIVED_YD;
}

bool BotAI::FollowWalksFail() const
{
    return _stopUnsticks >= BOT_STOP_FAILED_UNSTICKS && me->movespline->Finalized()
        && std::hypot(me->GetPositionX() - _stopUnstickX, me->GetPositionY() - _stopUnstickY) <= BOT_STOP_FAILED_YD;
}

void BotAI::UpdateStopFollow(Player* anchor, uint32 now)
{
    MotionMaster* const motion = me->GetMotionMaster();
    // A follow generator another path installed gives way to the stop.
    if (me->HasUnitState(UNIT_STATE_FOLLOW))
        motion->Remove(FOLLOW_MOTION_TYPE);

    bool const newTarget = _followTarget != anchor->GetGUID();
    bool const fresh = newTarget || !_following || !_stop.LastMs || getMSTimeDiff(_stop.LastMs, now) > BOT_STOP_RESUME_MS;
    if (fresh)
    {
        char const* const why = newTarget || !_following ? "start" : "resume";
        _followTarget = anchor->GetGUID();
        _following = true;
        if (!newTarget && (!_followResumeLogMs || getMSTimeDiff(_followResumeLogMs, now) >= BOT_FOLLOW_RESUME_RELOG_MS))
        {
            _followResumeLogMs = now ? now : 1;
            _followEventKey.clear();
        }
        EmitFollow("following", anchor, 0, 0, why);
        _stop = FollowStop();
        _stopReplans = 0;
        _stopCutSinceMs = 0;
        _stallBestMs = 0;
    }
    _stop.LastMs = now ? now : 1;
    NoteAnchorTrail(anchor);

    // A use link (the Den's Ethereal Pyres) owns the walk while it applies. A held nav-link approach walk runs
    // alone (the stop follow neither walks nor re-plans over it); after the anchor used the link, a follower still on the
    // near side walks to its own point in that mouth, where `BotCrossOrders::TryCross` takes the link, instead of toward the anchor's
    // position on the far side; while the anchor stands in the mouth, every stop lies inside it.
    BotCrossOrders::UseLinkHint const useLink = BotCrossOrders::FollowUseLink(me, anchor);
    _stopMouth = StopMouth();
    if (useLink.What == BotCrossOrders::UseLinkHint::Approach)
    {
        _stop.Has = false;
        // An approach held beside the anchor (a fall, a knockback, the anchor came back) is not the way.
        if (me->GetExactDist(anchor) <= BOT_STALL_APPROACH_NEAR_ANCHOR_YD && BotCrossOrders::DropApproach(me, "near_anchor"))
            return;
        // The approach's own progress toward the near mouth, by the stall rule (5 yd gain or 20 yd move in
        // 30 s out of combat); one that makes none is dropped and the follower teleported.
        UpdateFollowStall(anchor, now, useLink.Nx, useLink.Ny, useLink.Nz, STALL_GOAL_APPROACH_MOUTH);
        return;
    }
    if (useLink.What != BotCrossOrders::UseLinkHint::None)
    {
        _stopMouth.Has = true;
        _stopMouth.X = useLink.Nx;
        _stopMouth.Y = useLink.Ny;
        _stopMouth.Z = useLink.Nz;
        _stopMouth.R = std::max(1.0f, useLink.Radius * BOT_STOP_MOUTH_FRACTION);
    }
    // A follower whose walk stopped gaining on its goal (the anchor; the near mouth after the anchor crossed a
    // use link from it) is stuck, whatever its path's shape (a corridor cut at the polygon cap or by a closed door too).
    {
        bool const crossed = useLink.What == BotCrossOrders::UseLinkHint::Crossed;
        if (UpdateFollowStall(anchor, now, crossed ? useLink.Nx : anchor->GetPositionX(), crossed ? useLink.Ny : anchor->GetPositionY(),
                crossed ? useLink.Nz : anchor->GetPositionZ(), crossed ? STALL_GOAL_CROSSED_MOUTH : STALL_GOAL_ANCHOR))
            return;
    }

    if (useLink.What == BotCrossOrders::UseLinkHint::Crossed)
    {
        if (_stop.Has && std::hypot(_stop.X - useLink.Nx, _stop.Y - useLink.Ny) <= _stopMouth.R)
        {
            WalkToStop(anchor, now);
            return;
        }
        if (now < _stop.NextTestMs)
            return;
        float px = useLink.Nx, py = useLink.Ny, pz = useLink.Nz;
        for (uint32 draw = 0; draw < 8; ++draw)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.5f, std::max(0.6f, _stopMouth.R * 0.75f));
            float x = useLink.Nx + std::cos(a) * r, y = useLink.Ny + std::sin(a) * r, z = useLink.Nz;
            bool hit = false;
            if (!BotSteer::MeshRay(me->GetMap(), me->GetPhaseShift(), useLink.Nx, useLink.Ny, useLink.Nz, x, y, z, hit) || hit
                || SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD))
                continue;
            px = x;
            py = y;
            pz = z;
            break;
        }
        _stop = FollowStop();
        _stop.Has = true;
        _stop.X = px;
        _stop.Y = py;
        _stop.Z = pz;
        _stop.From = "use_link";
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        ClaimSpot(px, py);
        WalkToStop(anchor, now);
        return;
    }

    // An anchor past the steering horizon is walked to (the far leg's own planner), as the follow generator did.
    if (me->GetExactDist2d(anchor) > BotSteer::STEER_HORIZON_YD)
    {
        _stop.Has = false;
        if (MayMove(MoveOwner::Follow, "follow"))
        {
            // The carry lane's way round a creature that waits for its carry boss (`BotCarryOrders`).
            float wx = anchor->GetPositionX(), wy = anchor->GetPositionY(), wz = anchor->GetPositionZ();
            // Its answer where the creatures nobody has pulled shut the way is the member's own place.
            if (BotCarryOrders::WaypointRound(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), wx, wy, wz, "follow")
                && me->GetExactDist2d(wx, wy) <= BOT_STOP_ARRIVED_YD && ShutOffFrom(anchor, now, "way_shut"))
                return;
            BotSteer::MoveTo(me, wx, wy, wz, "follow");
        }
        return;
    }

    if (now < _stop.NextTestMs)
        return;
    _stop.NextTestMs = now + BOT_STOP_TEST_MS;

    float const followDistance = sBotConfig->Follow.Distance;
    if (_stop.Has)
    {
        char const* fail = StopFails(anchor, _stop.X, _stop.Y, _stop.Z, followDistance
            + (_stop.Tier >= 3 ? BOT_STOP_KEEP_FAR_YD : _stop.Tier >= 2 ? BOT_STOP_RELAXED_FAR_YD : BOT_STOP_FAR_YD));
        // The follower's own path still reaches the held stop (a slower re-test, or at once after a z change).
        if (!fail && (now >= _stop.NextReachMs || std::fabs(me->GetPositionZ() - _stop.ReachZ) > BOT_STOP_REACH_STEP_Z_YD))
        {
            uint32 paths = 0;
            _stop.NextReachMs = now + BOT_STOP_REACH_TEST_MS;
            _stop.ReachZ = me->GetPositionZ();
            if (!StopReached(_stop.X, _stop.Y, _stop.Z, paths))
                fail = "reach";
        }
        // A follower standing on its stop also asks the gather hold's own question from where it stands (within
        // BOT_STOP_ARRIVED_YD of the stop): an eye line that grazes geometry passes at the stop and fails here.
        if (!fail && _stop.Arrived && me->movespline->Finalized() && !BotSteer::UnitsEyesMeet(anchor, me))
            fail = "sight_here";
        // A stop under a lasting harmful area is never walked to: the walk would wait at the area's rim until it is gone.
        if (!fail && !_stop.Arrived && me->GetMap()->IsDungeon() && InLastingGround(_stop.X, _stop.Y))
            fail = "ground";
        if (!fail)
        {
            WalkToStop(anchor, now);
            return;
        }
        _stopLastFail = fail;
        ++_stopReplans;
        _stop.Has = false;
    }
    PickFollowStop(anchor, now, fresh);
    if (_stop.Has)
        WalkToStop(anchor, now);
}

void BotAI::PickFollowStop(Player* anchor, uint32 now, bool fresh)
{
    float const followDistance = sBotConfig->Follow.Distance;
    float const nearYd = followDistance + BOT_STOP_NEAR_YD;
    float const farYd = followDistance + BOT_STOP_FAR_YD;
    float const relaxedYd = followDistance + BOT_STOP_RELAXED_FAR_YD;
    Map* const map = me->GetMap();
    PhaseShift const& phase = me->GetPhaseShift();
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();

    // The soft tests: the party healer's reach and the run's next target in sight (when the anchor sees it).
    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    bool const meHealer = HoldsHealerPosture(me);
    float const healRange = sBotRotationMgr->HealRange(meHealer ? me : healer ? healer : me);
    std::vector<Player*> members;
    if (meHealer)
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        members.push_back(member);
    Creature* next = BotPullerOrders::FollowNextTarget(me);
    if (next && !anchor->IsWithinLOSInMap(next))
        next = nullptr;
    auto softFails = [&](float x, float y, float z) -> char const*
    {
        if (healer && healer != me && healer->GetExactDist(x, y, z) > healRange)
            return "heal";
        if (meHealer)
            for (Player* member : members)
                if (member->GetExactDist(x, y, z) > healRange)
                    return "heal";
        if (next && next->GetExactDist2d(x, y) <= BOT_STOP_NEXT_TARGET_YD
            && !BotEyesMeet(map, phase, x, y, BotSteer::EyeZ(map, phase, x, y, z, me->GetCollisionHeight()), next))
            return "next_target";
        return nullptr;
    };

    std::map<std::string, uint32> fails;
    uint32 tested = 0;
    // The follower's own path reaches the candidate, the last and costliest test, at most
    // BOT_STOP_REACH_PATHS pathfinds per pick.
    uint32 paths = 0;
    auto reaches = [&](float x, float y, float z) -> bool
    {
        if (paths >= BOT_STOP_REACH_PATHS && me->GetExactDist(x, y, z) > BOT_STOP_REACH_YD)
        {
            ++fails["reach_cap"];
            return false;
        }
        if (StopReached(x, y, z, paths))
            return true;
        ++fails["reach"];
        return false;
    };
    auto take = [&](float x, float y, float z, char const* from, uint32 tier)
    {
        _stopCutSinceMs = 0;
        _stopPathCut = false;
        _stop = FollowStop();
        _stop.Has = true;
        _stop.X = x;
        _stop.Y = y;
        _stop.Z = z;
        _stop.From = from;
        _stop.Tier = tier;
        _stop.Tested = tested;
        _stop.Paths = paths;
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        _stop.NextReachMs = now + BOT_STOP_REACH_TEST_MS;
        _stop.ReachZ = me->GetPositionZ();
        ClaimSpot(x, y);
    };

    // A follower that stands (no walk in flight) where every test passes stays there.
    float const mx = me->GetPositionX(), my = me->GetPositionY(), mz = me->GetPositionZ();
    if (me->movespline->Finalized())
    {
        ++tested;
        float const d = std::hypot(mx - ax, my - ay);
        char const* why = d < nearYd ? "near" : nullptr;
        if (!why)
            why = StopFails(anchor, mx, my, mz, followDistance + BOT_STOP_HERE_FAR_YD);
        // The spot the follower stands on is judged from its real position, the question the held stop's
        // `sight_here` test asks: a spot that passed here and failed there would be taken and dropped every test.
        if (!why && !BotSteer::UnitsEyesMeet(anchor, me))
            why = "sight";
        if (!why && SpotCrowded(me, mx, my, BOT_STOP_SPREAD_YD, true))
            why = "crowded";
        if (!why)
            why = softFails(mx, my, mz);
        if (!why && !StopReached(mx, my, mz, paths))
            why = "reach";
        if (!why)
        {
            take(mx, my, mz, "here", 0);
            return;
        }
        ++fails[std::string("here_") + why];
    }

    // The anchor's walked route, the anchor first: a stop on it goes through the door and round the corner it took.
    std::vector<std::array<float, 3>> line;
    line.push_back({ ax, ay, az });
    for (auto it = _anchorTrail.rbegin(); it != _anchorTrail.rend(); ++it)
        if (std::hypot((*it)[0] - line.back()[0], (*it)[1] - line.back()[1]) > 0.05f)
            line.push_back(*it);

    float const want = followDistance + BOT_STOP_WANT_YD + frand(0.0f, BOT_STOP_WANT_SPREAD_YD);
    std::vector<float> along;
    along.push_back(want);
    for (float k = 1.0f; k <= BOT_STOP_TRAIL_BACK_YD; k += 1.0f)
    {
        if (want + k <= BOT_STOP_TRAIL_BACK_YD)
            along.push_back(want + k);
        if (want - k >= nearYd)
            along.push_back(want - k);
    }

    struct Base { float X, Y, Z; char const* From; };
    std::vector<Base> bases;
    // The anchor stands in a use link's mouth: the stop is a point of that mouth.
    if (_stopMouth.Has)
        for (uint32 i = 0; i < 12; ++i)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.0f, _stopMouth.R * 0.7f);
            bases.push_back({ _stopMouth.X + std::cos(a) * r, _stopMouth.Y + std::sin(a) * r, _stopMouth.Z, "mouth" });
        }
    for (float s : along)
    {
        float bx, by, bz;
        if (PointAlong(line, s, bx, by, bz))
            bases.push_back({ bx, by, bz, "trail" });
    }
    // A trail too short for the band (the anchor just arrived, or stood still): points round the anchor on the follower's
    // side, at a random bearing within a third of a turn either way.
    if (bases.size() < 4)
    {
        float const toMe = std::atan2(my - ay, mx - ax);
        for (uint32 i = 0; i < 10; ++i)
        {
            float const a = toMe + frand(-float(M_PI) / 3.0f, float(M_PI) / 3.0f);
            float const r = want + frand(-1.0f, 1.0f);
            bases.push_back({ ax + std::cos(a) * r, ay + std::sin(a) * r, az, "ring" });
        }
    }

    bool haveHard = false, haveRelaxed = false;
    Base hard{}, relaxed{};
    std::vector<BotGroundWalk::Disk> ground = map->IsDungeon() ? LastingGround(nullptr) : std::vector<BotGroundWalk::Disk>();
    for (BotGroundWalk::Disk& disk : ground)
        disk.Radius += BotHazard::CLOSE_RELEASE_MARGIN;
    for (Base const& base : bases)
    {
        for (uint32 draw = 0; draw < 2; ++draw)
        {
            ++tested;
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(BOT_STOP_JITTER_MIN_YD, BOT_STOP_JITTER_MAX_YD);
            float x = base.X + std::cos(a) * r, y = base.Y + std::sin(a) * r, z = base.Z;
            bool hit = false;
            if (!BotSteer::MeshRay(map, phase, ax, ay, az, x, y, z, hit))
            {
                ++fails["no_mesh"];
                continue;
            }
            float const d = std::hypot(x - ax, y - ay);
            // A point the raycast pulled back (a wall or a mesh edge next to the anchor) is judged at the pulled-back
            // point against the band's near edge less one trail step.
            if (d < (hit ? std::max(BOT_STOP_CLIPPED_NEAR_MIN_YD, nearYd - BOT_STOP_TRAIL_STEP_YD) : nearYd)
                && !_stopMouth.Has)
            {
                ++fails[hit ? "near_clipped" : "near"];
                continue;
            }
            if (d > relaxedYd)
            {
                ++fails["band"];
                continue;
            }
            if (SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD))
            {
                ++fails["crowded"];
                continue;
            }
            if (BotGroundWalk::Covered(x, y, ground))
            {
                ++fails["ground"];
                continue;
            }
            if (char const* why = StopFails(anchor, x, y, z, relaxedYd))
            {
                ++fails[why];
                continue;
            }
            if (d > farYd)
            {
                if (!haveRelaxed)
                {
                    if (!reaches(x, y, z))
                        continue;
                    haveRelaxed = true;
                    relaxed = { x, y, z, base.From };
                }
                ++fails["far"];
                continue;
            }
            if (char const* why = softFails(x, y, z))
            {
                if (!haveHard)
                {
                    if (!reaches(x, y, z))
                        continue;
                    haveHard = true;
                    hard = { x, y, z, base.From };
                }
                ++fails[why];
                continue;
            }
            if (!reaches(x, y, z))
                continue;
            take(x, y, z, base.From, 0);
            return;
        }
    }
    if (haveHard)
    {
        take(hard.X, hard.Y, hard.Z, hard.From, 1);
        return;
    }
    if (haveRelaxed)
    {
        take(relaxed.X, relaxed.Y, relaxed.Z, relaxed.From, 2);
        return;
    }

    // Nothing passes: a follower whose own spot sees the anchor (and is no farther than BOT_STOP_KEEP_FAR_YD, out of every
    // resting creature's reach) keeps it as its stop; any other walks to the anchor's own position (the walk hold waits for
    // it there), unless that lies in such a reach itself.
    // The follower's own path to the anchor is cut when it is incomplete (or none) or ends on another floor
    // than the anchor's: a follower that stands below the anchor's floor neither keeps its spot nor walks at the anchor.
    // A path Detour cut to its first MAX_PATH_LENGTH polygons (a long way round: a member walking back from the entrance
    // after a revive) or that a closed door cut is no floor cut: that walk goes on as before.
    PathGenerator anchorPath(me);
    anchorPath.CalculatePath(ax, ay, az, false);
    ++paths;
    G3D::Vector3 const anchorEnd = anchorPath.GetActualEndPosition();
    bool const anchorLong = anchorPath.GetPolyLength() >= MAX_PATH_LENGTH;
    bool const anchorDoor = anchorPath.GetDoorCut().Cut;
    bool const cut = !anchorLong && !anchorDoor && ((anchorPath.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
        || std::fabs(anchorEnd.z - az) > BOT_STOP_Z_YD);
    _stopPathCut = cut;
    bool const keep = !cut && std::hypot(mx - ax, my - ay) <= followDistance + BOT_STOP_KEEP_FAR_YD
        && BotEyesMeet(map, phase, mx, my, BotSteer::EyeZ(map, phase, mx, my, mz, me->GetCollisionHeight()), anchor)
        && (BotWakeGate::MemberMoveAllowed(me, mx, my, mz, "follow", 0.0f, false)
            // The anchor stands in such a reach itself: beside it is no better place, and the way lane leads both out of it.
            || !BotWakeGate::MemberMoveAllowed(me, ax, ay, az, "follow", 0.0f, false));
    bool const far = !keep;
    if (!_stopNoneLogMs || getMSTimeDiff(_stopNoneLogMs, now) >= BOT_STOP_NONE_RELOG_MS)
    {
        _stopNoneLogMs = now ? now : 1;
        std::string why;
        for (auto const& f : fails)
            why += Trinity::StringFormat("{}{}:{}", why.empty() ? "" : ",", f.first, f.second);
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "stop");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("phase", "none").Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist2d(anchor))
            .UInt("tested", tested).UInt("paths", paths).UInt("trail", uint32(line.size())).Str("fails", why)
            .Bool("to_anchor", far && !cut).Bool("kept", keep).Bool("fresh", fresh).Bool("cut", cut)
            .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).Real("anchor_path_end_z", anchorEnd.z)
            .UInt("anchor_path_polys", anchorPath.GetPolyLength()).Bool("anchor_path_door", anchorDoor).Emit();
    }
    if (keep)
    {
        take(mx, my, mz, "keep", 3);
        return;
    }
    if (!cut || me->IsInCombat())
        _stopCutSinceMs = 0;
    else
    {
        // The cut holds the follower where it stands (no walk at an anchor it cannot reach) for
        // BOT_STOP_CUT_HOLD_MS, then it is teleported to the anchor's position - the way the reference bots bring a
        // follower that fell off the floor back to its master (mod-playerbots `AuriayaFallFromFloorAction`).
        _stop = FollowStop();
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        if (!_stopCutSinceMs)
        {
            _stopCutSinceMs = now ? now : 1;
            _stopCutPicks = 0;
            _stopCutHoldLogged = false;
        }
        ++_stopCutPicks;
        // A member that dropped off a ledge into a pocket under the anchor's floor (Shadowfang Keep's hall,
        // z 94 over 92) jumps back to where it stood before the drop, once per drop, ahead of the teleport.
        if (TryClimbBack(anchor, ax, ay, az, now))
        {
            _stopCutSinceMs = 0;
            return;
        }
        if (getMSTimeDiff(_stopCutSinceMs, now) < BOT_STOP_CUT_HOLD_MS)
            return;
        uint32 const holdMs = getMSTimeDiff(_stopCutSinceMs, now);
        // No teleport where it cannot help. A follower already beside the anchor gains nothing; an anchor off the
        // navmesh (the Den of Nalorakk tank in an unmeshed pit 12 yd under the floor, whose path from the floor above is
        // FARFROMPOLY_END) keeps every path cut, so the teleport would drop the follower beside it and repeat every
        // BOT_STOP_CUT_HOLD_MS. The follower holds where it stands until the anchor moves back onto the mesh (the
        // anchor's own underworld recovery) or the cut ends; one row per hold.
        float const anchorYd3 = std::sqrt((mx - ax) * (mx - ax) + (my - ay) * (my - ay) + (mz - az) * (mz - az));
        char const* holdWhy = nullptr;
        float anchorPolyYd = -1.0f;
        // A follower beside the anchor still gets the first teleport (a ledge or island a few yards off the anchor's floor
        // is a real cut); it holds only when it still stands where its last cut teleport put it, beside the same spot.
        if (anchorYd3 <= BOT_STOP_CUT_NEAR_YD && _stopCutTele.Has && _stopCutTele.MapId == me->GetMapId()
            && me->GetExactDist(_stopCutTele.X, _stopCutTele.Y, _stopCutTele.Z) <= BOT_STOP_CUT_NEAR_YD)
            holdWhy = "near";
        else if (anchorPath.GetPathType() & PATHFIND_FARFROMPOLY_END)
            holdWhy = "anchor_off_mesh";
        else
        {
            BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(map, phase, ax, ay), ax, ay, az,
                { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
            if (atAnchor.Found)
                anchorPolyYd = atAnchor.Dist;
            if (!atAnchor.Found || atAnchor.Dist > BotSteer::UNDERWORLD_POLY_YD)
                holdWhy = "anchor_off_mesh";
        }
        if (holdWhy)
        {
            if (!_stopCutHoldLogged)
            {
                _stopCutHoldLogged = true;
                Group const* group = me->GetGroup();
                BotEvent ev("Group", "follow", "unstick");
                ev.Bot(me);
                GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
                ev.Str("anchor", anchor->GetName()).Real("anchor_yd", anchorYd3).Str("why", "cut").Str("mode", "hold")
                    .Str("reason", holdWhy).Bool("teleported", false).UInt("hold_picks", _stopCutPicks).UInt("hold_ms", holdMs)
                    .Real("from_x", mx).Real("from_y", my).Real("from_z", mz)
                    .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).UInt("anchor_path_polys", anchorPath.GetPolyLength())
                    .Real("anchor_path_end_x", anchorEnd.x).Real("anchor_path_end_y", anchorEnd.y).Real("anchor_path_end_z", anchorEnd.z)
                    .Real("anchor_poly_yd", anchorPolyYd)
                    .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
            }
            return;
        }
        _stopCutSinceMs = 0;
        float const fx = mx, fy = my, fz = mz;
        bool const ok = BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
        if (ok)
            _stopCutTele = { true, me->GetMapId(), ax, ay, az };
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "unstick");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
            .Str("why", "cut").Str("mode", "teleport").Bool("teleported", ok).UInt("hold_picks", _stopCutPicks)
            .UInt("hold_ms", holdMs)
            .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
            .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).UInt("anchor_path_polys", anchorPath.GetPolyLength())
            .Real("anchor_path_end_x", anchorEnd.x).Real("anchor_path_end_y", anchorEnd.y).Real("anchor_path_end_z", anchorEnd.z)
            .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
        _stopUnreached = 0;
        _anchorTrail.clear();
        return;
    }
    if (far)
    {
        _stop = FollowStop();
        _stop.LastMs = now ? now : 1;
        float wx = ax, wy = ay, wz = az;
        if (WalkPastGround(wx, wy, wz, "follow_stop_anchor") != BotGroundWalk::GroundLeg::Hold && MayMove(MoveOwner::Follow, "follow_stop_anchor"))
            BotSteer::MoveTo(me, wx, wy, wz, "follow_stop_anchor", nullptr, 0.5f, /*straightPath=*/true);
    }
    else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
}

void BotAI::WalkToStop(Player* anchor, uint32 now)
{
    MotionMaster* const motion = me->GetMotionMaster();
    float const off = std::hypot(me->GetPositionX() - _stop.X, me->GetPositionY() - _stop.Y);
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    bool const ownWalk = _stop.Move && active && static_cast<void const*>(active) == _stop.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    if (off <= BOT_STOP_ARRIVED_YD && (!ownWalk || me->movespline->Finalized()))
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        {
            motion->Remove(CHASE_MOTION_TYPE);
            me->StopMoving();
        }
        if (!_stop.Arrived)
        {
            _stop.Arrived = true;
            _stopUnreached = 0;
            _stopUnsticks = 0;
            // One row per stop reached: where, how it was picked, whether the follower standing there sees the anchor,
            // and the nearest other member (the spread).
            float nearest = -1.0f;
            std::string nearestName;
            if (Group const* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* member = reference.GetSource())
                        if (member != me && member->IsInWorld() && member->GetMap() == me->GetMap())
                        {
                            float const d = me->GetExactDist2d(member);
                            if (nearest < 0.0f || d < nearest)
                            {
                                nearest = d;
                                nearestName = member->GetName();
                            }
                        }
            bool const sees = BotSteer::UnitsEyesMeet(me, anchor);
            Group const* group = me->GetGroup();
            BotEvent ev("Group", "follow", "stop");
            ev.Bot(me);
            GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
            ev.Str("phase", "arrived").Str("from", _stop.From).UInt("tier", _stop.Tier).UInt("tested", _stop.Tested)
                .UInt("paths", _stop.Paths).Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist2d(anchor)).Bool("anchor_los", sees)
                .Real("nearest_yd", nearest).Str("nearest", nearestName).UInt("replans", _stopReplans)
                .Str("last_fail", _stopLastFail).Bool("in_combat", me->IsInCombat())
                .Real("stop_x", _stop.X).Real("stop_y", _stop.Y).Real("stop_z", _stop.Z).Emit();
            _stopReplans = 0;
        }
        return;
    }
    if (ownWalk && !me->movespline->Finalized())
        return;
    // A held walk (a cast, a root) resumes on its own.
    if (ownWalk && (me->HasUnitState(UNIT_STATE_NOT_MOVE) || me->IsMovementPreventedByCasting()))
        return;
    if (_stop.Issued)
    {
        // The last walk ended (or never started) short of the stop.
        if (std::hypot(me->GetPositionX() - _stop.IssueX, me->GetPositionY() - _stop.IssueY) < 1.0f)
            ++_stop.Short;
        if (_stop.Short >= BOT_STOP_SHORT_WALKS)
        {
            _stopLastFail = "unreached";
            ++_stopReplans;
            _stop.Has = false;
            if (++_stopUnreached >= BOT_STOP_UNREACHED_PICKS)
                StopUnstick(anchor, now, "unreached");
            return;
        }
    }
    // A member on its way back to the tank from an errand goes round the packs not pulled yet, waypoint by waypoint, and every leg
    // round the lasting ground on it. A member that waits at such ground's rim has not failed to walk.
    float wx = _stop.X, wy = _stop.Y, wz = _stop.Z;
    bool const round = BotCarryOrders::WaypointRound(me, _stop.X, _stop.Y, _stop.Z, wx, wy, wz, "follow_stop");
    BotGroundWalk::GroundLeg const ground = WalkPastGround(wx, wy, wz, "follow_stop");
    if (ground == BotGroundWalk::GroundLeg::Hold)
    {
        _stop.Issued = false;
        return;
    }
    _stop.Issued = true;
    _stop.IssueX = me->GetPositionX();
    _stop.IssueY = me->GetPositionY();
    if (!MayMove(MoveOwner::Follow, "follow_stop"))
        return;
    BotSteer::Issue issue;
    if (round || ground == BotGroundWalk::GroundLeg::Round)
        BotSteer::MoveTo(me, wx, wy, wz, "follow_stop", &issue);
    else
        BotSteer::MoveTo(me, _stop.X, _stop.Y, _stop.Z, "follow_stop", &issue, 0.2f, /*straightPath=*/true);
    MovementGenerator const* const now_active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    _stop.Move = issue.Issued && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE ? now_active : nullptr;
    if (!issue.Issued)
        ++_stop.Short;
}

bool BotAI::UpdateFollowStall(Player* anchor, uint32 now, float gx, float gy, float gz, uint8 goal)
{
    float const goalYd = me->GetExactDist(gx, gy, gz);
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();
    // A new goal (the anchor, a mouth the anchor crossed from, an approach's mouth) keeps the window's start time and
    // start position and re-measures the best distance to the new goal: a follower whose approach is released and taken
    // again without moving must still reach the teleport.
    if (_stallBestMs && goal != _stallGoal)
        _stallBestYd = goalYd;
    _stallGoal = goal;
    bool const anchorJumped = goal != STALL_GOAL_APPROACH_MOUTH && _stallBestMs && std::sqrt((ax - _stallAnchorX) * (ax - _stallAnchorX)
        + (ay - _stallAnchorY) * (ay - _stallAnchorY) + (az - _stallAnchorZ) * (az - _stallAnchorZ)) > BOT_STALL_ANCHOR_JUMP_YD;
    _stallAnchorX = ax;
    _stallAnchorY = ay;
    _stallAnchorZ = az;
    if (_stallBestMs && !me->IsInCombat() && goalYd > BOT_STALL_NEAR_YD
        && (!_stallStrandProbeMs || getMSTimeDiff(_stallStrandProbeMs, now) >= BOT_STALL_STRANDED_PROBE_MS))
    {
        _stallStrandProbeMs = now ? now : 1;
        PathGenerator own(me);
        own.CalculatePath(gx, gy, gz, false);
        PathType const type = own.GetPathType();
        G3D::Vector3 const end = own.GetActualEndPosition();
        float const endGap = std::sqrt((end.x - gx) * (end.x - gx) + (end.y - gy) * (end.y - gy) + (end.z - gz) * (end.z - gz));
        _stallStranded = (type & PATHFIND_NOPATH)
            || ((type & PATHFIND_INCOMPLETE) && own.GetPolyLength() < MAX_PATH_LENGTH && endGap > BOT_STALL_NEAR_YD);
    }
    else if (!_stallBestMs || me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD)
        _stallStranded = false;
    bool const moved = _stallBestMs && !_stallStranded && me->GetExactDist(_stallX, _stallY, _stallZ) > BOT_STALL_MOVE_YD;
    if (me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD || anchorJumped || moved || !_stallBestMs
        || goalYd < _stallBestYd - BOT_STALL_GAIN_YD)
    {
        _stallX = me->GetPositionX();
        _stallY = me->GetPositionY();
        _stallZ = me->GetPositionZ();
        _stallBestMs = (me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD) ? 0 : (now ? now : 1);
        _stallBestYd = goalYd;
        return false;
    }
    uint32 const stalledMs = getMSTimeDiff(_stallBestMs, now);
    uint32 const stallMs = _stallStranded ? BOT_STALL_STRANDED_MS : BOT_STALL_MS;
    if (stalledMs < stallMs)
        return false;

    // An approach that made no progress is dropped and the follower goes to the teleport at once.
    bool const approachDropped = goal == STALL_GOAL_APPROACH_MOUTH && BotCrossOrders::DropApproach(me, "stalled");
    // Stuck: the link approach first (it owns the walk from the next tick, FollowUseLink's Approach hint) ...
    if (!approachDropped && BotCrossOrders::TryApproach(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "stalled"))
    {
        _stallBestMs = 0;
        return true;
    }
    if (!approachDropped && stalledMs < stallMs + BOT_STALL_LINK_ASK_MS)
        return false;

    // ... else the teleport to the anchor's position.
    PathGenerator path(me);
    path.CalculatePath(ax, ay, az, false);
    G3D::Vector3 const end = path.GetActualEndPosition();
    float const fx = me->GetPositionX(), fy = me->GetPositionY(), fz = me->GetPositionZ();

    // An anchor with no navmesh polygon within UNDERWORLD_POLY_YD stands off the mesh (fallen below an instance's
    // floor, stranded over a void): a follower put beside it is stranded with it. The follower holds where it stands
    // and the stall window starts over, so the teleport is asked again once the anchor is back on the mesh; one row per
    // window.
    {
        BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(me->GetMap(), me->GetPhaseShift(), ax, ay),
            ax, ay, az, { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
        if (!atAnchor.Found || atAnchor.Dist > BotSteer::UNDERWORLD_POLY_YD)
        {
            Group const* group = me->GetGroup();
            BotEvent ev("Group", "follow", "unstick");
            ev.Bot(me);
            GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
            ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
                .Str("why", "stalled").Str("mode", "hold").Str("reason", "anchor_off_mesh").Bool("teleported", false)
                .UInt("hold_ms", stalledMs).Real("anchor_poly_yd", atAnchor.Found ? atAnchor.Dist : -1.0f)
                .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
                .UInt("anchor_path_type", uint32(path.GetPathType()))
                .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
            _stallBestMs = now ? now : 1;
            _stallBestYd = goalYd;
            return false;
        }
    }

    bool const ok = BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
        .Str("why", "stalled").Str("mode", "teleport").Bool("teleported", ok).UInt("hold_ms", stalledMs).Bool("stranded", _stallStranded)
        .Str("goal", goal == STALL_GOAL_APPROACH_MOUTH ? "approach_mouth" : goal == STALL_GOAL_CROSSED_MOUTH ? "crossed_mouth" : "anchor")
        .Real("goal_yd", goalYd).Real("best_yd", _stallBestYd)
        .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
        .UInt("anchor_path_type", uint32(path.GetPathType())).UInt("anchor_path_polys", path.GetPolyLength())
        .Bool("anchor_path_door", path.GetDoorCut().Cut)
        .Real("anchor_path_end_x", end.x).Real("anchor_path_end_y", end.y).Real("anchor_path_end_z", end.z)
        .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
    _stallBestMs = 0;
    _stopUnreached = 0;
    _stopCutSinceMs = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _anchorTrail.clear();
    return true;
}

bool BotAI::ShutOffFrom(Player* anchor, uint32 now, char const* why)
{
    if (!anchor || !anchor->IsAlive() || anchor->GetMap() != me->GetMap() || anchor->IsInCombat() || me->IsInCombat()
        || me->GetExactDist(anchor) <= BotSteer::STEER_HORIZON_YD)
        return false;
    if (!_shutOff.Note(now, me->GetPositionX(), me->GetPositionY()))
        return false;
    uint32 const heldMs = getMSTimeDiff(_shutOff.SinceMs, now);
    _shutOff = BotWayRules::ShutClock();
    return RegroupUnstick(anchor, heldMs, why);
}

bool BotAI::RegroupUnstick(Player* anchor, uint32 heldMs, char const* hold)
{
    if (!anchor || !anchor->IsInWorld() || anchor->GetMap() != me->GetMap())
        return false;
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();
    float const fx = me->GetPositionX(), fy = me->GetPositionY(), fz = me->GetPositionZ();
    float const anchorYd = std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az));
    // An anchor with no navmesh polygon within UNDERWORLD_POLY_YD stands off the mesh: a member put beside it is
    // stranded with it.
    BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(me->GetMap(), me->GetPhaseShift(), ax, ay),
        ax, ay, az, { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
    bool const anchorOnMesh = atAnchor.Found && atAnchor.Dist <= BotSteer::UNDERWORLD_POLY_YD;
    bool const ok = anchorOnMesh && BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", anchorYd).Str("why", "regroup").Str("mode", anchorOnMesh ? "teleport" : "hold")
        .Str("reason", anchorOnMesh ? "" : "anchor_off_mesh").Str("hold", hold ? hold : "").Bool("teleported", ok).UInt("hold_ms", heldMs)
        .Bool("stranded", _stallStranded).Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
        .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
    if (!ok)
        return false;
    uint32 const now = getMSTime();
    BotCrossOrders::DropApproach(me, "regroup");
    _stallBestMs = 0;
    _stallStranded = false;
    _stopUnreached = 0;
    _stopUnsticks = 0;
    _stopCutSinceMs = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _anchorTrail.clear();
    return true;
}

void BotAI::StopUnstick(Player* anchor, uint32 now, char const* why)
{
    PathGenerator path(me);
    path.CalculatePath(_stop.X, _stop.Y, _stop.Z, false);
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist(anchor)).UInt("nudges", _stopUnreached)
        .Str("why", why).Str("mode", "stop")
        .Real("slot_x", _stop.X).Real("slot_y", _stop.Y).Real("slot_z", _stop.Z).UInt("slot_path_type", uint32(path.GetPathType()))
        .Real("slot_path_end_x", path.GetActualEndPosition().x).Real("slot_path_end_y", path.GetActualEndPosition().y)
        .Real("slot_path_end_z", path.GetActualEndPosition().z)
        .Real("anchor_x", anchor->GetPositionX()).Real("anchor_y", anchor->GetPositionY()).Real("anchor_z", anchor->GetPositionZ())
        .Emit();
    if (std::hypot(me->GetPositionX() - _stopUnstickX, me->GetPositionY() - _stopUnstickY) > BOT_STOP_FAILED_YD)
    {
        _stopUnsticks = 0;
        _stopUnstickX = me->GetPositionX();
        _stopUnstickY = me->GetPositionY();
    }
    ++_stopUnsticks;
    _stopUnreached = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _followUnstickUntilMs = now + BOT_FOLLOW_UNSTICK_MS;
    if (MayMove(MoveOwner::Follow, "follow_unstick"))
        BotSteer::MoveTo(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow_unstick", nullptr, 0.5f,
            /*straightPath=*/true);
}

void BotAI::StartFollow(Unit* target, char const* why)
{
    _followTarget = target->GetGUID();
    _following = true;

    float const distance = sBotConfig->Follow.Distance;

    // A party spreads over the arc behind its anchor instead of every follower
    // walking into the one point directly behind it; the
    // group's member order gives each follower its own slot. A lone follower
    // keeps the single point, and `Bot.Follow.Distance` keeps meaning exactly
    // what it always did - the gap along the follower's own slot, not a radius.
    FollowSlot const slot = ResolveFollowSlot(me, target);
    _followSlotAngle = slot.Angle;

    // A resume to the same target is written too (at most every `BOT_FOLLOW_RESUME_RELOG_MS`): the
    // dedup key below would hide the walk back to the slot after a fight.
    if (std::strcmp(why, "resume") == 0)
    {
        uint32 const now = getMSTime();
        if (!_followResumeLogMs || getMSTimeDiff(_followResumeLogMs, now) >= BOT_FOLLOW_RESUME_RELOG_MS)
        {
            _followResumeLogMs = now ? now : 1;
            _followEventKey.clear();
        }
    }
    EmitFollow("following", target, slot.Index, slot.Followers, why);

    if (!MayMove(MoveOwner::Follow, "StartFollow"))
        return;
    if (!BotSteer::SteerBeyondHorizon(me, target, "follow"))
        me->GetMotionMaster()->MoveFollow(target, distance, ChaseAngle(slot.Angle, slot.Tolerance));
}

void BotAI::EmitFollow(char const* state, Unit const* target, uint32 slot, uint32 of, char const* why)
{
    std::string key = std::string(state) + '|' + (target ? target->GetGUID().ToString() : std::string());
    if (key == _followEventKey)
        return;
    _followEventKey = std::move(key);

    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "follow");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("state", state).Str("target", target ? target->GetName() : std::string())
        .Str("target_guid", target ? target->GetGUID().ToString() : std::string())
        .UInt("slot", slot).UInt("of", of).Str("why", why).Emit();
}

void BotAI::StopFollow()
{
    if (!_following && _followTarget.IsEmpty())
        return;

    _following = false;
    _followTarget.Clear();

    EmitFollow("stopped", nullptr, 0, 0, "stop");

    if (me->HasUnitState(UNIT_STATE_FOLLOW))
    {
        me->GetMotionMaster()->Remove(FOLLOW_MOTION_TYPE);
        me->StopMoving();
    }
    // The walk to a follow stop ends with the follow (the stand or the chase that replaces it starts here).
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    if (_stop.Move && active && static_cast<void const*>(active) == _stop.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    _stop = FollowStop();
}
