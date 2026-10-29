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

#include "BotSteer.h"
#include "BotEventLog.h"
#include "GridDefines.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementDefines.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include <cmath>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

namespace
{
    // Per-bot steering state: the caller's target, the current leg point and its bearing offset.
    struct SteerState
    {
        bool Has = false;
        float DstX = 0.0f, DstY = 0.0f, DstZ = 0.0f;
        bool LegIsFar = false;          // the current point is a horizon leg, not the target
        float LegX = 0.0f, LegY = 0.0f, LegZ = 0.0f;
        int32 TurnDeg = 0;
        uint32 Legs = 0;                // legs issued toward this target
        char const* DstShortcut = nullptr; // computed once per target (events only)
        uint32 BlockedUntilMs = 0;      // no new bearing search before this
        uint32 BlockedEmitMs = 0;       // last Travel.steer.blocked for this target
        bool Falling = false;           // a fall to the ground was launched and has not landed
    };

    std::mutex StateLock;
    std::unordered_map<ObjectGuid, SteerState> States;

    constexpr int32 TURNS_DEG[] = { 0, 30, -30, 60, -60 };
    constexpr uint32 BLOCKED_RETRY_MS = 1000;
    constexpr uint32 BLOCKED_EMIT_MS = 10000;
    constexpr float FALL_MIN_YD = 10.0f;        // hovering this far above the ground falls first
    constexpr float FALL_PROBE_LIFT_YD = 2.0f;  // the fall probe starts this far above the bot

    float PathLength(Movement::PointsArray const& pts)
    {
        float len = 0.0f;
        for (size_t i = 1; i < pts.size(); ++i)
            len += (pts[i] - pts[i - 1]).length();
        return len;
    }

    char const* ShortcutCause(PathGenerator const& path)
    {
        return (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "none";
    }

    // A path the bot may walk: a navmesh path, or TrinityCore's deliberate straight line (a unit that can
    // swim or fly far from a poly: NOT_USING_PATH with cause "none"). A straight line caused by missing
    // navmesh data (no_navmesh, ignore_pathfinding, start_tile, dest_tile) or NOPATH never drives a walk.
    bool Walkable(Player* bot, PathGenerator const& path)
    {
        PathType const type = path.GetPathType();
        if (type & PATHFIND_NOPATH)
            return false;
        if (type & PATHFIND_NOT_USING_PATH)
        {
            char const* cause = path.GetShortcutCause();
            if (!cause || std::string_view(cause) != "none")
                return false;
        }
        if (type == PATHFIND_NORMAL)
            return true;

        // A path the navmesh did not complete ends in a straight line to the point, and a spline has no
        // collision: one through a floor or a wall moves the bot through it. A player's client collides there,
        // so the line is walkable only when nothing solid lies between its ends (each lifted
        // FALL_PROBE_LIFT_YD, so a line along a ramp does not start under its surface).
        Movement::PointsArray const& pts = path.GetPath();
        if (pts.size() < 2)
            return true;
        G3D::Vector3 const& a = pts[pts.size() - 2];
        G3D::Vector3 const& b = pts.back();
        bool const los = bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), a.x, a.y, a.z + FALL_PROBE_LIFT_YD,
            b.x, b.y, b.z + FALL_PROBE_LIFT_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        return los;
    }
}

bool BotSteer::MoveTo(Player* bot, float x, float y, float z, char const* caller, Issue* issue, float sameTargetYd)
{
    if (issue)
        *issue = Issue();

    ObjectGuid const guid = bot->GetGUID();
    SteerState st;
    {
        std::lock_guard<std::mutex> lock(StateLock);
        st = States[guid];
    }

    uint32 const now = getMSTime();
    bool const events = sBotEventLog->Enabled();
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const pointRunning = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
        && !bot->movespline->Finalized();
    bool const sameTarget = st.Has && std::hypot(st.DstX - x, st.DstY - y) <= sameTargetYd;

    // The fall launched below runs until the bot lands; nothing steers from mid-air.
    if (st.Falling)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE && !bot->movespline->Finalized())
            return false;
        st.Falling = false;
    }

    if (sameTarget)
    {
        if (issue)
            issue->DstShortcut = st.DstShortcut ? st.DstShortcut : "none";
        // A direct walk is never re-issued while it runs (the MoveToArriving rule); a horizon leg
        // hands over to the next one when it ended or the bot is within LEG_REPLAN_YD of its point.
        if (pointRunning && (!st.LegIsFar || bot->GetExactDist2d(st.LegX, st.LegY) > LEG_REPLAN_YD))
            return false;
        if (st.BlockedUntilMs && now < st.BlockedUntilMs)
            return false;
    }
    else
    {
        st = SteerState();
        st.Has = true;
    }
    // A moving chase target keeps its steering state but steers to where the target is now.
    st.DstX = x;
    st.DstY = y;
    st.DstZ = z;

    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    float const bz = bot->GetPositionZ();
    float const d2 = std::hypot(x - bx, y - by);

    // A bot has no client to apply gravity: one saved or left in mid-air (a dismount, a flight that ended
    // above ground, CAN_FLY without FLYING) hovers there, off the navmesh, so no path starts from it. It
    // falls first, as a player would, and steers from the ground. The probe starts FALL_PROBE_LIFT_YD above the
    // bot: on a ramp the bot's (navmesh) z lies under the collision surface, and a ray from there passes through
    // the ramp to the floor below it.
    if (!bot->GetTransport() && !bot->IsFlying() && !bot->IsInWater())
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + FALL_PROBE_LIFT_YD, true, MAX_FALL_DISTANCE);
        if (ground > INVALID_HEIGHT && bz - ground > FALL_MIN_YD)
        {
            if (events && !st.DstShortcut)
            {
                PathGenerator direct(bot);
                direct.CalculatePath(x, y, z, false);
                st.DstShortcut = ShortcutCause(direct);
            }
            st.Falling = true;
            motion->LaunchMoveSpline([bx, by, ground](Movement::MoveSplineInit& init)
            {
                init.MoveTo(bx, by, ground, false);
                init.SetFall();
            }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
            if (events)
                BotEvent("Travel", "steer", "fall").Bot(bot).Str("caller", caller)
                    .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("ground_z", ground).Real("drop", bz - ground)
                    .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Emit();
            {
                std::lock_guard<std::mutex> lock(StateLock);
                States[guid] = st;
            }
            if (issue)
            {
                issue->Issued = true;
                issue->X = bx;
                issue->Y = by;
                issue->Z = ground;
                issue->Leg = true;
            }
            return true;
        }
    }

    float px = x, py = y, pz = z;
    int32 turn = 0;
    bool far = false;
    PathType pathType = PATHFIND_BLANK;
    char const* legCause = "none";
    size_t points = 0;
    float pathLen = 0.0f;
    bool accepted = false;
    std::string tries;

    if (d2 <= STEER_HORIZON_YD)
    {
        // Inside the horizon: the target itself, when the navmesh has a path to it. A target whose z is
        // off the mesh (a guide point under or over the ground) is walked to the ground under it instead:
        // TrinityCore answers either with a straight line (PATHFIND_NOT_USING_PATH / NOPATH) that walks
        // the bot into the terrain.
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        if (!st.DstShortcut)
            st.DstShortcut = ShortcutCause(path);
        if (Walkable(bot, path))
        {
            accepted = true;
            pathType = path.GetPathType();
            legCause = ShortcutCause(path);
            points = path.GetPath().size();
            pathLen = PathLength(path.GetPath());
        }
        else
        {
            tries = Trinity::StringFormat("direct:{}:{:.1f}:{}", uint32(path.GetPathType()), z,
                (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "-");
            // The target's (x, y) on another floor: first the floor near the bot's own height (a guide z
            // on an overhang above the bot's floor), then the top-down ground. Each candidate within
            // 0.5 yd of a z already tried is skipped.
            Map* const map = bot->GetMap();
            float tried[3] = { z, 0.0f, 0.0f };
            uint32 nTried = 1;
            auto probe = [&](char const* label, float gz)
            {
                if (accepted || !(gz > INVALID_HEIGHT))
                    return;
                for (uint32 i = 0; i < nTried; ++i)
                    if (std::fabs(gz - tried[i]) <= 0.5f)
                        return;
                tried[nTried++] = gz;
                PathGenerator ground(bot);
                ground.CalculatePath(x, y, gz, false);
                if (Walkable(bot, ground))
                {
                    accepted = true;
                    pz = gz;
                    pathType = ground.GetPathType();
                    legCause = ShortcutCause(ground);
                    points = ground.GetPath().size();
                    pathLen = PathLength(ground.GetPath());
                }
                else
                    tries += Trinity::StringFormat(" {}:{}:{:.1f}:{}", label, uint32(ground.GetPathType()), gz,
                        (ground.GetPathType() & PATHFIND_NOT_USING_PATH) ? ground.GetShortcutCause() : "-");
            };
            probe("floor", map->GetHeight(bot->GetPhaseShift(), x, y, bz + 5.0f, true, 100.0f));
            float gz = map->GetHeight(bot->GetPhaseShift(), x, y, std::max(z, bz) + 50.0f, true, MAX_FALL_DISTANCE);
            if (!(gz > INVALID_HEIGHT))
                gz = map->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT, true, MAX_FALL_DISTANCE);
            probe("ground", gz);
        }
    }
    else
    {
        far = true;
        if (events && !st.DstShortcut)
        {
            PathGenerator direct(bot);
            direct.CalculatePath(x, y, z, false);
            st.DstShortcut = ShortcutCause(direct);
        }

        // Each refused bearing, for Travel.steer.blocked: turn:path_type:leg z:shortcut cause.

        float const bearing = std::atan2(y - by, x - bx);
        for (int32 t : TURNS_DEG)
        {
            float const a = bearing + float(t) * float(M_PI) / 180.0f;
            float const lx = bx + STEER_HORIZON_YD * std::cos(a);
            float const ly = by + STEER_HORIZON_YD * std::sin(a);
            float lz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), lx, ly, bz + 50.0f, true, MAX_FALL_DISTANCE);
            // Ground rising more than 50 yd above the bot within the leg: probe from the top instead.
            if (!(lz > INVALID_HEIGHT))
                lz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), lx, ly, MAX_HEIGHT, true, MAX_FALL_DISTANCE);
            if (!(lz > INVALID_HEIGHT))
                lz = bz;

            PathGenerator path(bot);
            path.CalculatePath(lx, ly, lz, false);
            if (!Walkable(bot, path))
            {
                if (events)
                    tries += Trinity::StringFormat("{}{}:{}:{:.1f}:{}", tries.empty() ? "" : " ", t, uint32(path.GetPathType()), lz,
                        (path.GetPathType() & PATHFIND_NOT_USING_PATH) ? path.GetShortcutCause() : "-");
                continue;
            }

            accepted = true;
            px = lx;
            py = ly;
            pz = lz;
            turn = t;
            pathType = path.GetPathType();
            legCause = ShortcutCause(path);
            points = path.GetPath().size();
            pathLen = PathLength(path.GetPath());
            break;
        }
    }

    if (issue)
        issue->DstShortcut = st.DstShortcut ? st.DstShortcut : "none";

    if (!accepted)
    {
        st.BlockedUntilMs = now + BLOCKED_RETRY_MS;
        if (events && (!st.BlockedEmitMs || getMSTimeDiff(st.BlockedEmitMs, now) >= BLOCKED_EMIT_MS))
        {
            st.BlockedEmitMs = now;
            BotEvent("Travel", "steer", "blocked").Bot(bot).Str("caller", caller)
                .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Real("d2", d2)
                .UInt("legs", st.Legs).Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Str("tries", tries)
                .Bool("flying", bot->IsFlying()).Bool("can_fly", bot->CanFly()).Bool("swimming", bot->IsInWater()).Emit();
        }
        std::lock_guard<std::mutex> lock(StateLock);
        States[guid] = st;
        return false;
    }

    st.BlockedUntilMs = 0;
    st.LegIsFar = far;
    st.LegX = px;
    st.LegY = py;
    st.LegZ = pz;
    st.TurnDeg = turn;
    ++st.Legs;

    motion->MovePoint(0, px, py, pz);

    if (events)
        BotEvent("Travel", "steer", "leg").Bot(bot).Str("caller", caller)
            .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
            .Real("leg_x", px).Real("leg_y", py).Real("leg_z", pz)
            .Int("turn_deg", turn).UInt("leg", st.Legs).Bool("far", far).Real("d2", d2)
            .UInt("path_type", uint32(pathType)).UInt("points", points).Real("path_len", pathLen)
            .Str("leg_cause", legCause ? legCause : "none")
            .Str("dst_shortcut", st.DstShortcut ? st.DstShortcut : "none").Emit();

    if (issue)
    {
        issue->Issued = true;
        issue->X = px;
        issue->Y = py;
        issue->Z = pz;
        issue->Leg = far;
    }

    std::lock_guard<std::mutex> lock(StateLock);
    States[guid] = st;
    return true;
}

bool BotSteer::SteerBeyondHorizon(Player* bot, Unit const* target, char const* caller)
{
    if (!target || target->GetMap() != bot->GetMap() || bot->GetExactDist2d(target) <= STEER_HORIZON_YD)
        return false;

    // A chase target moves: the same steering state holds while it stays within 30 yd of where it was.
    MoveTo(bot, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), caller, nullptr, 30.0f);
    return true;
}
