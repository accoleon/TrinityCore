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

#include "tc_catch2.h"
#include "BotDungeonPackMath.h"
#include <limits>
#include <vector>

using namespace BotDungeonPackMath;
using Catch::Approx;

namespace
{
    struct Node
    {
        float X;
        float Y;
        float Z;
        uint32 DelayMs = 0;
    };

    constexpr float Margin = 5.0f;   // BOT_DUNGEON_CLEAR_SPOT_MARGIN
    constexpr float Height = 6.0f;   // BOT_DUNGEON_CLEAR_SPOT_HEIGHT

    uint32 NodeDelay(Node const& node) { return node.DelayMs; }
}

TEST_CASE("Pack math: the nearest point of a segment is clamped to its ends", "[botdungeonpackmath]")
{
    SegmentPoint const mid = NearestOnSegment2D(0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 4.0f, 5.0f, 3.0f);
    REQUIRE(mid.X == Approx(5.0f));
    REQUIRE(mid.Y == Approx(0.0f));
    REQUIRE(mid.Z == Approx(2.0f));
    REQUIRE(mid.T == Approx(0.5f));

    SegmentPoint const before = NearestOnSegment2D(0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 4.0f, -3.0f, 1.0f);
    REQUIRE(before.T == 0.0f);
    REQUIRE(before.X == 0.0f);

    SegmentPoint const after = NearestOnSegment2D(0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 4.0f, 14.0f, -1.0f);
    REQUIRE(after.T == 1.0f);
    REQUIRE(after.X == Approx(10.0f));
    REQUIRE(after.Z == Approx(4.0f));

    // A zero-length segment is its one point.
    SegmentPoint const dot = NearestOnSegment2D(2.0f, 2.0f, 1.0f, 2.0f, 2.0f, 1.0f, 5.0f, 6.0f);
    REQUIRE(dot.T == 0.0f);
    REQUIRE(dot.X == 2.0f);
    REQUIRE(dot.Y == 2.0f);
}

TEST_CASE("Pack math: segment distance is the distance to the nearest point", "[botdungeonpackmath]")
{
    REQUIRE(SegmentDistance2D(0.0f, 0.0f, 10.0f, 0.0f, 5.0f, 3.0f) == Approx(3.0f));
    REQUIRE(SegmentDistance2D(0.0f, 0.0f, 10.0f, 0.0f, 13.0f, 4.0f) == Approx(5.0f));
    REQUIRE(SegmentDistance2D(0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 4.0f) == Approx(5.0f));
    SegmentPoint const p = NearestOnSegment2D(1.0f, 2.0f, 0.0f, 7.0f, -3.0f, 0.0f, 4.0f, 4.0f);
    REQUIRE(SegmentDistance2D(1.0f, 2.0f, 7.0f, -3.0f, 4.0f, 4.0f) == Approx(std::hypot(p.X - 4.0f, p.Y - 4.0f)));
}

TEST_CASE("Pack math: the cluster radius test includes its edge", "[botdungeonpackmath]")
{
    REQUIRE(InRadius2D(3.0f, 4.0f, 0.0f, 0.0f, 25.0f));
    REQUIRE_FALSE(InRadius2D(3.0f, 4.1f, 0.0f, 0.0f, 25.0f));
    REQUIRE(InRadius2D(10.0f, 10.0f, 10.0f, 10.0f, 0.0f));
}

TEST_CASE("Pack math: a roamer's margin is to the nearest spot on its floor", "[botdungeonpackmath]")
{
    std::vector<RoamSpot> const spots{ { 0.0f, 0.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f, 8.0f }, { 0.0f, 5.0f, 20.0f, 0.0f } };
    // 20 yd from the first spot: 20 - (10 aggro + 5 margin) = 5.
    REQUIRE(RoamSpotMargin(spots, 10.0f, Margin, Height, 20.0f, 0.0f, 0.0f) == Approx(-13.0f));   // the second: 10 - 23
    REQUIRE(RoamSpotMargin({ spots[0] }, 10.0f, Margin, Height, 20.0f, 0.0f, 0.0f) == Approx(5.0f));
    // The third spot is 20 yd up: off the point's floor, it never reaches.
    REQUIRE(RoamSpotMargin({ spots[2] }, 10.0f, Margin, Height, 0.0f, 5.0f, 0.0f) == std::numeric_limits<float>::max());
    REQUIRE(RoamSpotMargin({}, 10.0f, Margin, Height, 0.0f, 0.0f, 0.0f) == std::numeric_limits<float>::max());
    // The height band is inclusive.
    REQUIRE(RoamSpotMargin({ spots[0] }, 0.0f, Margin, Height, 10.0f, 0.0f, 6.0f) == Approx(5.0f));
}

TEST_CASE("Pack math: a loop wraps, a back-and-forth path turns at its ends", "[botdungeonpackmath]")
{
    int d = 1;
    REQUIRE(CourseStep(0, d, 4, false) == 1);
    REQUIRE(CourseStep(3, d, 4, false) == 0);
    REQUIRE(d == 1);

    d = 1;
    REQUIRE(CourseStep(2, d, 4, true) == 3);
    REQUIRE(CourseStep(3, d, 4, true) == 2);
    REQUIRE(d == -1);
    REQUIRE(CourseStep(1, d, 4, true) == 0);
    REQUIRE(CourseStep(0, d, 4, true) == 1);
    REQUIRE(d == 1);
}

TEST_CASE("Pack math: the nearest node and the start direction", "[botdungeonpackmath]")
{
    std::vector<Node> const line{ { 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f } };
    REQUIRE(NearestNode2D(line, 12.0f, 1.0f) == 1);
    REQUIRE(NearestNode2D(line, 26.0f, -1.0f) == 3);
    REQUIRE(NearestNode2D(std::vector<Node>{}, 0.0f, 0.0f) == 0);

    // A loop always walks forward.
    REQUIRE(CourseStartDirection(line, 3, false, 30.0f, 0.0f) == 1);
    // Back and forth: back from the last node; back when nearer the segment to the previous node.
    REQUIRE(CourseStartDirection(line, 3, true, 30.0f, 0.0f) == -1);
    std::vector<Node> const bend{ { 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }, { 10.0f, 10.0f, 0.0f } };
    REQUIRE(CourseStartDirection(bend, 1, true, 8.0f, 0.5f) == -1);
    REQUIRE(CourseStartDirection(bend, 1, true, 10.5f, 3.0f) == 1);
    REQUIRE(CourseStartDirection(bend, 0, true, 1.0f, 0.0f) == 1);
}

TEST_CASE("Pack math: a patrol's return time walks its course until a point is in reach", "[botdungeonpackmath]")
{
    // A loop round a square, 40 yd a side; the spot is at the far corner.
    std::vector<Node> const square{ { 0.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 0.0f }, { 40.0f, 40.0f, 0.0f }, { 0.0f, 40.0f, 0.0f } };
    std::vector<RoamSpot> const spots{ { 40.0f, 40.0f, 0.0f, 0.0f } };
    // Aggro 5 + margin 5: reach 10 yd. From node 0 toward node 1, then up the second side to 30 yd: 40 + 30 = 70 yd.
    uint32 const ms = CourseReturnMs(square, 1, 1, false, 0.0f, 0.0f, 0.0f, 2.0f, spots, 5.0f, Margin, Height, NodeDelay);
    REQUIRE(ms == 35000);

    // A node delay on the way is added.
    std::vector<Node> delayed = square;
    delayed[1].DelayMs = 4000;
    REQUIRE(CourseReturnMs(delayed, 1, 1, false, 0.0f, 0.0f, 0.0f, 2.0f, spots, 5.0f, Margin, Height, NodeDelay) == 39000);

    // A spot on another floor is never reached: two laps, then no return.
    std::vector<RoamSpot> const above{ { 40.0f, 40.0f, 30.0f, 0.0f } };
    REQUIRE(CourseReturnMs(square, 1, 1, false, 0.0f, 0.0f, 0.0f, 2.0f, above, 5.0f, Margin, Height, NodeDelay)
        == std::numeric_limits<uint32>::max());

    // Back and forth along a line: walking back from the far end toward the spot at the start.
    std::vector<Node> const line{ { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 0.0f } };
    std::vector<RoamSpot> const start{ { 0.0f, 0.0f, 0.0f, 0.0f } };
    int d = -1;
    size_t const next = CourseStep(2, d, line.size(), true);
    REQUIRE(next == 1);
    REQUIRE(CourseReturnMs(line, next, d, true, 40.0f, 0.0f, 0.0f, 1.0f, start, 5.0f, Margin, Height, NodeDelay) == 30000);
}

TEST_CASE("Pack math: the density gate's order before the nearby count", "[botdungeonpackmath]")
{
    // Health first, even with the party fighting at its cap.
    REQUIRE(PullGateBeforeNearby(50.0f, 40.0f, 2, 3, 4, 12.0f) == PullGate::Health);
    REQUIRE(PullGateBeforeNearby(50.0f, 50.0f, 2, 2, 4, 12.0f) == PullGate::Engaged);
    REQUIRE(PullGateBeforeNearby(0.0f, 1.0f, 0, 9, 4, 12.0f) == PullGate::CountNearby);
    // In a keystone run a pull of the route is not passed over for the crowd round its head; any other run keeps the bound.
    REQUIRE(PullGateBeforeNearby(0.0f, 100.0f, 0, 0, RouteMaxNearby(20, 12), 12.0f) == PullGate::Open);
    REQUIRE(PullGateBeforeNearby(0.0f, 100.0f, 0, 0, RouteMaxNearby(0, 12), 12.0f) == PullGate::CountNearby);
    REQUIRE(PullGateBeforeNearby(50.0f, 40.0f, 0, 0, RouteMaxNearby(20, 12), 12.0f) == PullGate::Health);
    REQUIRE(PullGateBeforeNearby(0.0f, 1.0f, 2, 1, 0, 12.0f) == PullGate::Open);
    REQUIRE(PullGateBeforeNearby(0.0f, 1.0f, 2, 1, 4, 0.0f) == PullGate::Open);
}
