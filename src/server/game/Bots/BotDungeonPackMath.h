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

// The dungeon run's pack and patrol geometry as free functions of plain numbers: the nearest point of a path
// segment, a roamer's margin to the spots a pull plans to use, the patrol course walk, the cluster radius test and
// the density gate's order. BotInstanceController's lanes call them; tests/game/BotDungeonPackMath.cpp checks them offline.

#ifndef TRINITYCORE_BOT_DUNGEON_PACK_MATH_H
#define TRINITYCORE_BOT_DUNGEON_PACK_MATH_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace BotDungeonPackMath
{
    /// The point of segment a-b nearest to (x, y) in 2D, its height on the segment, and its fraction `T` along it
    /// (0 for a zero-length segment).
    struct SegmentPoint
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        float T = 0.0f;
    };
    TC_GAME_API SegmentPoint NearestOnSegment2D(float ax, float ay, float az, float bx, float by, float bz, float x, float y);

    /// The 2D distance from (x, y) to segment a-b.
    TC_GAME_API float SegmentDistance2D(float ax, float ay, float bx, float by, float x, float y);

    /// Whether (x, y) is within the radius whose square is \a radiusSq of (cx, cy), in 2D.
    TC_GAME_API bool InRadius2D(float x, float y, float cx, float cy, float radiusSq);

    /// A point the patrol gate measures a roamer against (the tank's spot with the party spread, the head).
    struct RoamSpot
    {
        float X;
        float Y;
        float Z;
        float ExtraYd;
    };

    /// The margin of (\a px, \a py, \a pz) to the nearest spot: 2D distance minus the creature's reach there
    /// (\a aggro + \a margin + the spot's extra); a spot more than \a height off the point's floor never reaches
    /// (no spot in reach: `std::numeric_limits<float>::max()`).
    TC_GAME_API float RoamSpotMargin(std::vector<RoamSpot> const& spots, float aggro, float margin, float height, float px,
        float py, float pz);

    /// The node after \a i along a waypoint course of \a count nodes: a loop wraps to 0; a back-and-forth path turns
    /// at either end, \a direction (+1 forward, -1 back) following the turn.
    TC_GAME_API size_t CourseStep(size_t i, int& direction, size_t count, bool backAndForth);

    /// The index of the node of \a nodes nearest to (px, py) in 2D (`nodes.size()` for none).
    template <class Node>
    size_t NearestNode2D(std::vector<Node> const& nodes, float px, float py)
    {
        size_t at = nodes.size();
        float bestD = std::numeric_limits<float>::max();
        for (size_t i = 0; i < nodes.size(); ++i)
        {
            float const d = std::hypot(nodes[i].X - px, nodes[i].Y - py);
            if (d < bestD)
            {
                bestD = d;
                at = i;
            }
        }
        return at;
    }

    /// The direction a patroller at node \a at and (px, py) walks: forward on a loop; on a back-and-forth path back
    /// from its last node, or when it stands nearer the segment to the previous node than to the next one.
    template <class Node>
    int CourseStartDirection(std::vector<Node> const& nodes, size_t at, bool backAndForth, float px, float py)
    {
        size_t const count = nodes.size();
        int dir = 1;
        if (backAndForth)
        {
            if (at + 1 >= count)
                dir = -1;
            else if (at > 0 && SegmentDistance2D(nodes[at].X, nodes[at].Y, nodes[at - 1].X, nodes[at - 1].Y, px, py)
                < SegmentDistance2D(nodes[at].X, nodes[at].Y, nodes[at + 1].X, nodes[at + 1].Y, px, py))
                dir = -1;
        }
        return dir;
    }

    /// Walks the course from (fx, fy, fz) toward node \a to in steps of at most 2 yd, at most two laps, until a
    /// point is in reach of a spot (`RoamSpotMargin` <= 0). Returns the walk's time in ms at \a speed yd/s plus the
    /// node delays passed (\a delayMs of a node), or `std::numeric_limits<uint32>::max()` when no point is in reach.
    template <class Node, class DelayMs>
    uint32 CourseReturnMs(std::vector<Node> const& nodes, size_t to, int direction, bool backAndForth, float fx, float fy,
        float fz, float speed, std::vector<RoamSpot> const& spots, float aggro, float margin, float height, DelayMs delayMs)
    {
        size_t const count = nodes.size();
        float walked = 0.0f;
        uint32 delay = 0;
        int d = direction;
        for (size_t guard = 0; guard < 2 * count + 2; ++guard)
        {
            Node const& b = nodes[to];
            float const len = std::hypot(b.X - fx, b.Y - fy);
            uint32 const steps = std::max<uint32>(1, uint32(len / 2.0f));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                if (RoamSpotMargin(spots, aggro, margin, height, fx + t * (b.X - fx), fy + t * (b.Y - fy), fz + t * (b.Z - fz)) <= 0.0f)
                    return uint32((walked + t * len) / speed * 1000.0f) + delay;
            }
            walked += len;
            delay += delayMs(b);
            fx = b.X;
            fy = b.Y;
            fz = b.Z;
            to = CourseStep(to, d, count, backAndForth);
        }
        return std::numeric_limits<uint32>::max();
    }

    /// The density gate's checks before the nearby count, in their order: the puller's health under
    /// \a minHealthPct (0: off), then the creatures already fighting the party at \a maxEngaged (0: off); `Open`
    /// when the nearby cap is off (\a maxNearby 0 or \a radius <= 0), else `CountNearby`.
    enum class PullGate
    {
        Health,
        Engaged,
        Open,
        CountNearby,
    };
    TC_GAME_API PullGate PullGateBeforeNearby(float minHealthPct, float healthPct, uint32 maxEngaged, uint32 engaged,
        uint32 maxNearby, float radius);

    /// The bound on the hostiles round a pull's head for a pull of the route: none in a keystone run (\a keyLevel). The route orders its pulls and the
    /// gather's projection answers for their size; a pull passed over for its crowd stays in the way of every later one.
    constexpr uint32 RouteMaxNearby(uint32 keyLevel, uint32 maxNearby) { return keyLevel ? 0 : maxNearby; }
}

#endif
