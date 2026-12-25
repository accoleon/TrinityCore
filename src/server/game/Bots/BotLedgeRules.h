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

#ifndef TRINITYCORE_BOT_LEDGE_RULES_H
#define TRINITYCORE_BOT_LEDGE_RULES_H

#include "BotCorridorRules.h"
#include "BotPullApproach.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <vector>

/// The ledges of a corridor on plain values: where the recorded line falls to a lower floor that the navmesh does not join to the upper one, or joins
/// only by a far longer walk, the logged players jumped. `Find` reads such a place off the line and the floor (`BotRouteView::Ledges`), and
/// `BotPullApproach::Round` leads a way over it (`BotPullApproach::Drop`).
namespace BotLedgeRules
{
    using BotPullApproach::Drop;
    using BotPullApproach::Floor;
    using BotPullApproach::FloorStep;
    using BotPullApproach::Point;

    /// A lower step is walked. A fall below MAX_DROP_YD costs no health (`Player::HandleFall`: the damage begins at 14.57 yd).
    constexpr float MIN_DROP_YD = 3.0f;
    constexpr float MAX_DROP_YD = 14.5f;
    /// The farthest a jump leads from the upper floor's edge to where it lands, and how far past the lower floor's rim it lands where there is room.
    constexpr float MAX_GAP_YD = 14.0f;
    constexpr float INSIDE_YD = 1.0f;
    constexpr float STEP_YD = 0.5f;
    /// The recorded line lies a few yards beside the way: the edge is looked for on it first, then to either side.
    constexpr float ASIDE_YD[] = { 0.0f, 2.0f, -2.0f, 4.0f, -4.0f };
    /// A walk of the floor this many times the jump, and this much, is far longer than the jump.
    constexpr float FAR_TIMES = 2.0f;
    constexpr float FAR_YD = 15.0f;
    /// Two ledges with edges and landings this near each other are one.
    constexpr float SAME_YD = 4.0f;

    /// What the map answers.
    struct Ground
    {
        FloorStep Step;                                                                 // the floor leads straight there
        std::function<bool(Point at, float topZ, float bottomZ, Floor& floor)> At;      // a floor between two heights
        std::function<bool(Drop const& drop)> Clear;                                    // nothing stands in the jump's way
        std::function<float(Drop const& drop)> WalkYd;                                  // the walk from the edge to the landing; infinite for none
        std::function<bool(Drop const& drop)> Joined = [](Drop const&) { return true; };    // the way leads to the edge and on from the landing
    };

    inline float JumpYd(Drop const& drop)
    {
        return std::hypot(std::hypot(drop.To.X - drop.From.X, drop.To.Y - drop.From.Y), drop.To.Z - drop.From.Z);
    }

    /// Whether the floor's own walk of \a walkYd leaves the jump over \a drop a way of its own.
    inline bool WalksFar(Drop const& drop, float walkYd)
    {
        return walkYd > JumpYd(drop) * FAR_TIMES + FAR_YD;
    }

    /// Whether the floor of \a at leads straight between \a at and a place beside it, as a searched way steps there (\a onto) or on from there. The crest
    /// of a rock and a shelf in a cliff are floors nothing leads to.
    inline bool Beside(Ground const& ground, BotPullApproach::WalkPoint const& at, bool onto)
    {
        constexpr float RING_YD = 2.5f;
        constexpr float SameFloorYd = 2.5f;
        constexpr float DIAGONAL = 0.70710678f;
        constexpr float ROUND[][2] = { { 1.0f, 0.0f }, { DIAGONAL, DIAGONAL }, { 0.0f, 1.0f }, { -DIAGONAL, DIAGONAL }, { -1.0f, 0.0f },
            { -DIAGONAL, -DIAGONAL }, { 0.0f, -1.0f }, { DIAGONAL, -DIAGONAL } };
        return std::any_of(std::begin(ROUND), std::end(ROUND), [&](float const (&way)[2])
        {
            Point const beside{ at.X + way[0] * RING_YD, at.Y + way[1] * RING_YD }, here{ at.X, at.Y };
            Floor floor, end;
            if (!onto)
                return ground.Step(here, { at.Z, 0 }, beside, end);
            return ground.At(beside, at.Z + SameFloorYd, at.Z - SameFloorYd, floor) && ground.Step(beside, floor, here, end)
                && std::fabs(end.Z - at.Z) <= SameFloorYd;
        });
    }

    /// The ledge on \a stretch; false where its line does not fall, the floor leads down along it, or no floor lies in a jump's reach.
    inline bool Find(BotCorridorRules::Stretch const& stretch, Ground const& ground, Drop& found)
    {
        float const dx = stretch.To.X - stretch.From.X, dy = stretch.To.Y - stretch.From.Y;
        float const length = std::hypot(dx, dy);
        if (stretch.From.Z - stretch.To.Z < MIN_DROP_YD || length < STEP_YD || length > BotCorridorRules::GAP_YD)
            return false;
        float const ux = dx / length, uy = dy / length;
        for (float const aside : ASIDE_YD)
        {
            auto const at = [&](float yd) -> Point { return { stretch.From.X + ux * yd - uy * aside, stretch.From.Y + uy * yd + ux * aside }; };
            Floor floor;
            if (!ground.At(at(0.0f), stretch.From.Z + MIN_DROP_YD, stretch.From.Z - MIN_DROP_YD, floor))
                continue;
            float edgeYd = 0.0f;
            for (Floor next; edgeYd + STEP_YD <= length && ground.Step(at(edgeYd), floor, at(edgeYd + STEP_YD), next); edgeYd += STEP_YD)
                floor = next;
            // The floor leads down to the line's end.
            if (edgeYd + STEP_YD > length)
                continue;
            for (float yd = edgeYd + STEP_YD; yd <= edgeYd + MAX_GAP_YD; yd += STEP_YD)
            {
                Floor landing;
                if (!ground.At(at(yd), floor.Z - MIN_DROP_YD, floor.Z - MAX_DROP_YD, landing))
                    continue;
                float landYd = yd;
                for (Floor next; landYd < yd + INSIDE_YD && ground.Step(at(landYd), landing, at(landYd + STEP_YD), next); landYd += STEP_YD)
                    landing = next;
                Point const from = at(edgeYd), to = at(landYd);
                Drop const drop{ { from.first, from.second, floor.Z }, { to.first, to.second, landing.Z } };
                float const fall = drop.From.Z - drop.To.Z;
                if (fall < MIN_DROP_YD || fall > MAX_DROP_YD)
                    continue;
                if (ground.Clear(drop) && Beside(ground, drop.From, true) && Beside(ground, drop.To, false) && ground.Joined(drop)
                    && WalksFar(drop, ground.WalkYd(drop)))
                {
                    found = drop;
                    return true;
                }
                break;
            }
        }
        return false;
    }

    /// Adds \a drop to \a drops unless one of them is the same ledge.
    inline bool Add(std::vector<Drop>& drops, Drop const& drop)
    {
        for (Drop const& other : drops)
            if (std::hypot(other.From.X - drop.From.X, other.From.Y - drop.From.Y) <= SAME_YD && std::hypot(other.To.X - drop.To.X, other.To.Y - drop.To.Y) <= SAME_YD)
                return false;
        drops.push_back(drop);
        return true;
    }

    /// The drop of \a drops that lands at \a point, null for none: the leg to such a waypoint is jumped.
    inline Drop const* LandsAt(std::vector<Drop> const& drops, BotPullApproach::WalkPoint const& point)
    {
        constexpr float AtYd = 0.25f;
        for (Drop const& drop : drops)
            if (std::hypot(drop.To.X - point.X, drop.To.Y - point.Y) <= AtYd && std::fabs(drop.To.Z - point.Z) <= AtYd)
                return &drop;
        return nullptr;
    }

    /// What a bot does whose next waypoint is the landing of a drop.
    enum class Next : uint8
    {
        Jump,       // it stands at the edge
        ToEdge,     // it was moved off the edge and is still on the upper floor
        Over,       // it stands on the lower floor
    };
    constexpr float AT_EDGE_YD = 3.5f;
    inline Next NextAt(Drop const& drop, float x, float y, float z)
    {
        if (z - drop.To.Z < std::min(MIN_DROP_YD, (drop.From.Z - drop.To.Z) / 2.0f))
            return Next::Over;
        return std::hypot(x - drop.From.X, y - drop.From.Y) <= AT_EDGE_YD ? Next::Jump : Next::ToEdge;
    }

    /// Whether a bot at (\a x, \a y, \a z) takes \a drop: it stands on the upper floor near it, and its own walk to \a goal leads past creatures (\a shut), or
    /// is longer than the way over the edge by `SHORTER_YD` to a goal near the lower floor's height.
    constexpr float NEAR_YD = 80.0f;
    constexpr float LEVEL_YD = 8.0f;
    constexpr float SHORTER_YD = 10.0f;
    inline bool Leads(Drop const& drop, float x, float y, float z, BotPullApproach::WalkPoint const& goal, bool shut)
    {
        float const middle = (drop.From.Z + drop.To.Z) / 2.0f;
        return z > middle && std::fabs(z - drop.From.Z) <= LEVEL_YD && (shut || goal.Z < middle + 1.0f) && std::hypot(x - drop.From.X, y - drop.From.Y) <= NEAR_YD;
    }
    inline float OverYd(Drop const& drop, float x, float y, BotPullApproach::WalkPoint const& goal)
    {
        return std::hypot(x - drop.From.X, y - drop.From.Y) + JumpYd(drop) + std::hypot(goal.X - drop.To.X, goal.Y - drop.To.Y);
    }
    inline bool Takes(float overYd, float ownYd, bool shut)
    {
        return shut || overYd + SHORTER_YD < ownYd;
    }
}

#endif // TRINITYCORE_BOT_LEDGE_RULES_H
