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

#ifndef TRINITYCORE_BOT_FLOOR_RULES_H
#define TRINITYCORE_BOT_FLOOR_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <vector>

/// The floor decisions of a bot in an instance, on plain values so they are tested offline: whether a small step ends where a
/// path leads back to the floor it leaves (`BotFloor`), and how a member leaves a piece of ground with no way off
/// (`BotFloorOrders`). A closed part is a connected part of the navmesh of fewer than `CLOSED_PART_POLYS` polygons.
namespace BotFloorRules
{
    constexpr uint32 CLOSED_PART_POLYS = 256;

    /// The two ends of a step on the navmesh.
    struct Ends
    {
        bool StartOnMesh = false;
        bool StartClosed = false;       // the start's part is a closed one
        bool EndOnMesh = false;
        bool EndClosed = false;
        bool SamePart = false;          // the end's polygon is reached from the start's
        float RunYd = 0.0f;
        float RiseYd = 0.0f;            // the end's height over the start's
    };

    enum class Step : uint8 { Allowed, OffMesh, OtherPart, Climb };
    inline char const* StepName(Step step)
    {
        switch (step)
        {
            case Step::Allowed:   return "allowed";
            case Step::OffMesh:   return "off_mesh";
            case Step::OtherPart: return "other_part";
            case Step::Climb:     return "climb";
        }
        return "?";
    }

    /// The steepest ground a unit walks up rises about this much for each yard, and a step takes a sill of `STEP_SILL_YD`.
    constexpr float STEP_SLOPE = 1.2f;
    constexpr float STEP_SILL_YD = 1.5f;

    /// Whether a small step may end there. A step within one part is bounded by the climb alone. A step off the mesh, or onto a
    /// closed part from another, has no path back. One that starts off the mesh cannot be judged unless it ends on a closed part;
    /// one that leaves a closed part for an open one is the way off it, whatever the drop.
    inline Step JudgeStep(Ends const& ends)
    {
        if (ends.SamePart)
            return std::fabs(ends.RiseYd) <= STEP_SILL_YD + STEP_SLOPE * ends.RunYd ? Step::Allowed : Step::Climb;
        if (!ends.EndOnMesh)
            return ends.StartOnMesh ? Step::OffMesh : Step::Allowed;
        if (ends.EndClosed)
            return Step::OtherPart;
        if (!ends.StartOnMesh || ends.StartClosed)
            return Step::Allowed;
        return std::fabs(ends.RiseYd) <= STEP_SILL_YD + STEP_SLOPE * ends.RunYd ? Step::Allowed : Step::Climb;
    }

    /// Whether a floor exit may take a member onto the closed part that holds its target: only one it stands level with. A higher
    /// one is a ledge, and a member that follows another up there is stranded with it.
    inline bool ExitOntoPart(bool closed, bool standsOnIt, float riseYd)
    {
        return !closed || standsOnIt || std::fabs(riseYd) <= STEP_SILL_YD;
    }

    /// How far a running jump carries: the player's jump and run speed, landing \a dropYd below the start (negative: above it).
    inline float JumpReachYd(float dropYd, float runSpeed)
    {
        constexpr float JumpSpeed = 7.96f;
        constexpr float Gravity = 19.29f;
        float const under = JumpSpeed * JumpSpeed + 2.0f * Gravity * dropYd;
        return under <= 0.0f ? 0.0f : runSpeed * (JumpSpeed + std::sqrt(under)) / Gravity;
    }

    /// The deepest fall a player takes with little damage.
    constexpr float JUMP_DROP_MAX_YD = 20.0f;

    /// The ground speed of a jump off a closed part.
    constexpr float JUMP_SPEED = 8.0f;
    /// A spot not lower than this is no way down.
    constexpr float JUMP_DOWN_LEAST_YD = 1.0f;
    /// Whether a member with no walk out of a strike jumps down to a spot \a runYd away and \a dropYd lower: a player's jump carries there and it
    /// lands before the strike does, \a leftMs from now (-1: not known).
    inline bool JumpsOut(float runYd, float dropYd, float runSpeed, int32 leftMs)
    {
        return dropYd >= JUMP_DOWN_LEAST_YD && dropYd <= JUMP_DROP_MAX_YD && runYd <= JumpReachYd(dropYd, runSpeed)
            && (leftMs < 0 || runYd / JUMP_SPEED * 1000.0f <= float(leftMs));
    }

    /// The longest straight walk off a closed part, and the steepest yard of it.
    constexpr float STEP_OUT_MAX_YD = 15.0f;
    constexpr float STEP_OUT_STEEP_YD = 1.6f;
    /// Whether a member with no walk out of a strike, on a closed part of the navmesh level with the floor beside it (the top of a stone, a sunken
    /// slab), walks straight to a spot \a runYd away: no yard of the ground between is steeper than \a steepestYd, and it is there before the
    /// strike lands, \a leftMs from now (-1: not known).
    constexpr bool StepsOut(float runYd, float steepestYd, float runSpeed, int32 leftMs)
    {
        return runYd <= STEP_OUT_MAX_YD && steepestYd <= STEP_OUT_STEEP_YD && runSpeed > 0.0f
            && (leftMs < 0 || runYd / runSpeed * 1000.0f <= float(leftMs));
    }

    /// The deepest ledge a member jumps down from the open floor: the floor below it is still the party's.
    constexpr float LEDGE_DROP_YD = 5.0f;
    /// From the landing to the walk on.
    constexpr uint32 LAND_WALK_MS = 300;
    /// How far a member jumps toward a spot \a runYd away when it walks the rest: what a jump down the lowest ledge carries.
    inline float LedgeJumpYd(float runYd, float runSpeed)
    {
        return std::min(runYd, JumpReachYd(JUMP_DOWN_LEAST_YD, runSpeed));
    }
    /// Whether a member on the open floor with no walk out of a strike jumps down a ledge \a dropYd high and walks on to a spot \a runYd away:
    /// no yard after the landing is steeper than \a steepestYd, and it is there before the strike lands, \a leftMs from now.
    inline bool LedgeOut(float runYd, float dropYd, float steepestYd, float runSpeed, int32 leftMs)
    {
        if (runSpeed <= 0.0f || steepestYd > STEP_OUT_STEEP_YD || dropYd < JUMP_DOWN_LEAST_YD || dropYd > LEDGE_DROP_YD)
            return false;
        float const jumpYd = LedgeJumpYd(runYd, runSpeed);
        float const restMs = runYd > jumpYd ? float(LAND_WALK_MS) + (runYd - jumpYd) / runSpeed * 1000.0f : 0.0f;
        return jumpYd / JUMP_SPEED * 1000.0f + restMs <= float(leftMs);
    }

    enum class Leave : uint8 { Stay, Jump, Teleport };

    /// A member on ground with no way off, as the lane sees it.
    struct Stranded
    {
        bool OnMesh = false;            // on a closed part; else off the mesh
        bool FightsHere = false;        // an enemy the party fights stands on this ground too
        bool AtLink = false;            // a nav link's mouth is here: the crossing lane's
        bool HasFloor = false;          // a point of the party's floor is known
        uint32 SinceMs = 0;
        float RunYd = 0.0f;             // to that point
        float DropYd = 0.0f;            // the point lies this much lower
        bool Clear = false;             // nothing stands in the jump's way
        bool StrikeDue = false;         // an area about to strike covers the member: it does not wait
    };

    /// An area about to strike a point, its radius with the member's own reach.
    struct Strike
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };
    inline bool Struck(std::vector<Strike> const& strikes, float x, float y, float clearYd = 0.0f)
    {
        return std::any_of(strikes.begin(), strikes.end(), [&](Strike const& strike) { return std::hypot(x - strike.X, y - strike.Y) <= strike.Radius + clearYd; });
    }

    constexpr float LAND_CLEAR_YD = 1.0f;
    /// The place a member is put at (\a x, \a y): that point, or the nearest one round it that no strike covers and \a usable takes. False: none.
    template<typename Usable>
    bool LandingClear(std::vector<Strike> const& strikes, float& x, float& y, Usable const& usable)
    {
        constexpr uint32 Angles = 12;
        if (!Struck(strikes, x, y, LAND_CLEAR_YD))
            return true;
        for (float const radius : { 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 13.0f })
            for (uint32 i = 0; i < Angles; ++i)
            {
                float const angle = 2.0f * float(M_PI) * float(i) / float(Angles);
                float const atX = x + std::cos(angle) * radius, atY = y + std::sin(angle) * radius;
                if (Struck(strikes, atX, atY, LAND_CLEAR_YD) || !usable(atX, atY))
                    continue;
                x = atX;
                y = atY;
                return true;
            }
        return false;
    }

    constexpr uint32 LEAVE_CLOSED_MS = 4000;
    /// Ground the navmesh leaves out is often walked over; a member that stays on it is stranded.
    constexpr uint32 LEAVE_OFF_MESH_MS = 10000;

    inline Leave LeaveHow(Stranded const& at, float runSpeed)
    {
        if (at.FightsHere || at.AtLink || !at.HasFloor
            || (!at.StrikeDue && at.SinceMs < (at.OnMesh ? LEAVE_CLOSED_MS : LEAVE_OFF_MESH_MS)))
            return Leave::Stay;
        return at.Clear && at.DropYd <= JUMP_DROP_MAX_YD && at.RunYd <= JumpReachYd(at.DropYd, runSpeed) ? Leave::Jump : Leave::Teleport;
    }
}

#endif // TRINITYCORE_BOT_FLOOR_RULES_H
