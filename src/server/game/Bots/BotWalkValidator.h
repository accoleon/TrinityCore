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

#ifndef TRINITY_BOTWALKVALIDATOR_H
#define TRINITY_BOTWALKVALIDATOR_H

#include "Define.h"
#include "MoveSplineInitArgs.h"
#include <string>

class Unit;

/**
 * BotWalkValidator: the server-side ground physics a bot on a spline does not otherwise have.
 *
 * A unit moved by a server spline gets no client collision: the client sets its position straight to the
 * spline point (3.3.5a Movement.cpp RequestMove). A bot's spline leg is therefore judged before it launches,
 * by walking it from the bot's actual position in sampled steps with the player client's ground rules,
 * approximated with the server's own queries (Map::GetHeight with vmaps + ADT + GO floors, and the vmap /
 * dynamic-tree line of sight):
 *
 *  - the ground of each step is probed downward from the previous step's ground + the step-up reach;
 *  - a rise beyond the step-up height (one obstacle) or a run steeper than 50 degrees refuses the leg;
 *  - a drop beyond 1.849399 x the step length is a fall; a fall deeper than FALL_TOLERATED_YD refuses the
 *    leg unless the caller marks it a deliberate drop;
 *  - the leg's own z (the spline line) must lie on the probed ground within a tolerance (a buried point or a
 *    point on another floor refuses it);
 *  - a knee-height and a head-height ray between consecutive steps must not hit geometry.
 *
 * It is a point/segment approximation of the client's prism sweep (no radius clipping); see the .cpp.
 * Validation runs once per leg launch on the thread that launches it (a map update thread for a bot).
 */
namespace BotWalkValidator
{
    enum class Reason : uint8
    {
        Ok,
        StepUp,         // a rise beyond the step-up reach at one step (a wall, a ledge)
        TooSteep,       // a run steeper than 50 degrees over SLOPE_WINDOW_YD
        Fall,           // a drop deeper than FALL_TOLERATED_YD, the leg is not a deliberate drop
        NoGround,       // no ground within the probe below the walker (a hole, missing data under the leg)
        BelowGround,    // the spline line runs under the walked ground (a buried point, a floor below)
        AboveGround,    // the spline line runs above the walked ground (a floor above, a point in the air)
        KneeHit,        // the knee-height ray between two steps hits geometry
        HeadHit,        // the head-height ray between two steps hits geometry
    };

    char const* ReasonName(Reason reason);

    enum class Mode : uint8
    {
        Off = 0,        // never validate
        Log = 1,        // validate and report, never refuse
        Enforce = 2,    // a refused leg never launches
    };

    /// Bot.Travel.Executor.WalkValidator (0 off, 1 log only, 2 enforce).
    Mode CurrentMode();

    struct Options
    {
        bool DeliberateDrop = false;    // the caller drops on purpose: falls and a line above the ground are not refused
        bool FromPath = false;          // start at path[0] instead of the unit's position (a replayed leg)
        bool Jump = false;              // a deliberate jump (a nav link's straight spline): only the line itself is
                                        // judged, by knee/head rays along it, never by the ground walk
        bool FollowGround = false;      // the walk follows the probed ground; the path's own z is not judged against it
                                        // (no BelowGround/AboveGround), every other rule applies; not counted into Stats
        std::string* Trace = nullptr;   // when set, one line per walked step (`.bots walkcheck ... trace`)
    };

    struct Result
    {
        Reason Why = Reason::Ok;
        bool Validated = false;         // false: the leg was not judged (fewer than 2 points, no terrain data)
        uint32 Segment = 0;             // index of the path point that ends the first bad segment (1-based point index)
        float SegAX = 0.0f, SegAY = 0.0f, SegAZ = 0.0f;   // the refused segment's start (the walk's start on segment 1)
        float SegBX = 0.0f, SegBY = 0.0f, SegBZ = 0.0f;   // and its end, for a `.bots walkcheck` replay
        float X = 0.0f, Y = 0.0f;       // where the first bad step is
        float GroundZ = 0.0f;           // the walked ground there (the previous step's on StepUp/NoGround)
        float LineZ = 0.0f;             // the spline line's z there
        float Detail = 0.0f;            // the measure that failed (rise, drop, z gap, slope rise, ray height)
        float HitX = 0.0f, HitY = 0.0f, HitZ = 0.0f;  // a ray refusal: where the ray hit (vmap, else GO)
        bool HitGo = false;             // the hit is a GameObject (dynamic tree), not static vmap geometry
        uint32 Steps = 0;               // samples walked
        uint32 Probes = 0;              // GetHeight calls
        uint32 Rays = 0;                // line-of-sight calls
        float MaxBelow = 0.0f;          // the largest line-under-ground gap seen on the walked part
        float MaxAbove = 0.0f;          // the largest line-over-ground gap seen on the walked part
        bool StartHover = false;        // not judged: the bot stands over Z_TOL_ABOVE_YD above the collision ground
        bool Enclosed = false;          // the walk started where the body does not fit (rays waived until clear)
        uint32 Slides = 0;              // samples walked up to SLIDE_MAX_YD to the side of the line (an edge the line clips)
        float EndX = 0.0f, EndY = 0.0f, EndZ = 0.0f;  // the farthest committed walker point (the start when no step committed)
        float WalkedYd = 0.0f;          // the distance walked to it
        uint64 Ns = 0;                  // wall time of the validation
        bool Ok() const { return Why == Reason::Ok; }
    };

    /// True for a leg the validator judges: on the ground, not flying, not swimming, not on a transport or a vehicle.
    bool AppliesTo(Unit const* unit);

    // The unit stands on the surface of liquid deeper than it is tall: the map's liquid status is WATER_WALK
    // or ABOVE_WATER within 0.5 yd of the level (which Unit::IsInWater does not count), it has no water walking or hover
    // and is not flying, so it can dive.
    bool OnSwimmableSurface(Unit const* unit);

    /// Exact per-leg cost since the last reset (every Validate call that judged a leg), for `.bots walkcheck stats`.
    struct Stats
    {
        uint64 Legs = 0;
        uint64 Rejected = 0;
        uint64 WindowMs = 0;            // time since the last reset
        double P50Us = 0.0, P90Us = 0.0, P99Us = 0.0, MaxUs = 0.0, MeanUs = 0.0;
        double TotalUs = 0.0;
        uint64 Steps = 0, Probes = 0, Rays = 0;
        uint64 ByReason[9] = {};
    };
    Stats ReadStats(bool reset);

    /// Judge `path` walked by `unit`: the walk starts at the unit's actual position and follows path[1..]
    /// (path[0] is replaced by the unit's position, as the spline does).
    Result Validate(Unit const* unit, Movement::PointsArray const& path, Options const& options = Options());
}

#endif
