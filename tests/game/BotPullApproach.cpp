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
#include "BotPullApproach.h"
#include <cmath>

using namespace BotPullApproach;

namespace
{
    /// The walk of \a plan from \a from to \a to as points after the start.
    std::vector<Point> Walk(Plan const& plan, Point to)
    {
        std::vector<Point> walk = plan.Waypoints;
        walk.push_back(to);
        return walk;
    }

    bool OutsideEvery(Point p, std::vector<Threat> const& threats)
    {
        for (Threat const& t : threats)
            if (std::hypot(p.first - t.X, p.second - t.Y) < t.Radius)
                return false;
        return true;
    }
}

TEST_CASE("BotPullApproach::FirstOnSegment finds the nearest disk on the walk", "[BotPullApproach]")
{
    std::vector<Threat> const threats = {
        { 50.0f, 5.0f, 10.0f, 1 },      // on the walk, farther
        { 20.0f, -4.0f, 8.0f, 2 },      // on the walk, nearer
        { 40.0f, 40.0f, 10.0f, 3 },     // off the walk
    };
    float along = 0.0f;
    REQUIRE(FirstOnSegment({ 0.0f, 0.0f }, { 100.0f, 0.0f }, threats, &along) == 1);
    REQUIRE(along == Catch::Approx(20.0f));

    // A disk that holds the start does not count: the walker is inside it already.
    std::vector<Threat> const holding = { { 0.0f, 0.0f, 10.0f, 1 } };
    REQUIRE(FirstOnSegment({ 0.0f, 0.0f }, { 100.0f, 0.0f }, holding) == -1);

    // A walk that only grazes a rim needs no way round.
    std::vector<Threat> const grazed = { { 50.0f, 9.9f, 10.0f, 1 } };
    REQUIRE(FirstOnSegment({ 0.0f, 0.0f }, { 100.0f, 0.0f }, grazed) == -1);
}

TEST_CASE("BotPullApproach::Plans walks straight when nothing stands on the way", "[BotPullApproach]")
{
    std::vector<Threat> const threats = { { 50.0f, 30.0f, 10.0f, 1 } };
    std::vector<Plan> const plans = Plans({ 0.0f, 0.0f }, { 100.0f, 0.0f }, threats);
    REQUIRE(plans.size() == 1);
    REQUIRE(plans[0].Waypoints.empty());
    REQUIRE_FALSE(plans[0].Blocked);
    REQUIRE(plans[0].Side == 0);
    REQUIRE(plans[0].Length == Catch::Approx(100.0f));
}

TEST_CASE("BotPullApproach::Plans goes round a disk on the way on both sides, the shorter first", "[BotPullApproach]")
{
    // The disk sits a little above the line: going below it (clockwise) is shorter.
    std::vector<Threat> const threats = { { 50.0f, 4.0f, 15.0f, 1 } };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 100.0f, 0.0f };
    std::vector<Plan> const plans = Plans(from, to, threats);
    REQUIRE(plans.size() == 2);
    for (Plan const& plan : plans)
    {
        REQUIRE_FALSE(plan.Blocked);
        REQUIRE_FALSE(plan.Waypoints.empty());
        REQUIRE(plan.Length > 100.0f);
        // Every waypoint stands outside the disk, and no leg of the walk enters it.
        for (Point const& w : plan.Waypoints)
            REQUIRE(OutsideEvery(w, threats));
        REQUIRE(FirstOnWalk(from, Walk(plan, to), threats) == -1);
    }
    REQUIRE(plans[0].Length <= plans[1].Length);
    // Counter-clockwise round the disk from the start on its west side runs below it.
    REQUIRE(plans[0].Side == 1);
    REQUIRE(plans[0].Waypoints.front().second < 0.0f);
    REQUIRE(plans[1].Waypoints.front().second > 0.0f);
}

TEST_CASE("BotPullApproach::Plans goes round several disks on the way", "[BotPullApproach]")
{
    std::vector<Threat> const threats = {
        { 30.0f, 0.0f, 8.0f, 1 },
        { 70.0f, 2.0f, 8.0f, 2 },
    };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 100.0f, 0.0f };
    std::vector<Plan> const plans = Plans(from, to, threats);
    REQUIRE_FALSE(plans.empty());
    REQUIRE_FALSE(plans[0].Blocked);
    REQUIRE(FirstOnWalk(from, Walk(plans[0], to), threats) == -1);
    for (Point const& w : plans[0].Waypoints)
        REQUIRE(OutsideEvery(w, threats));
}

TEST_CASE("BotPullApproach::Plans names the blocker when the destination stands in a disk", "[BotPullApproach]")
{
    std::vector<Threat> const threats = {
        { 50.0f, 0.0f, 10.0f, 7 },      // on the way
        { 100.0f, 3.0f, 10.0f, 8 },     // holds the destination
    };
    std::vector<Plan> const plans = Plans({ 0.0f, 0.0f }, { 100.0f, 0.0f }, threats);
    REQUIRE(plans.size() == 2);
    for (Plan const& plan : plans)
    {
        REQUIRE(plan.Blocked);
        REQUIRE(plan.Blocker == 1);
    }
}

TEST_CASE("BotPullApproach::Plans refuses a way round past its waypoint bound", "[BotPullApproach]")
{
    // A wide disk: the way round takes five rim waypoints a side.
    std::vector<Threat> const threats = { { 10.0f, 0.0f, 60.0f, 1 } };
    std::vector<Plan> const plans = Plans({ -55.0f, 0.0f }, { 75.0f, 0.0f }, threats);
    REQUIRE(plans.size() == 2);
    REQUIRE_FALSE(plans[0].Blocked);
    REQUIRE(FirstOnWalk({ -55.0f, 0.0f }, Walk(plans[0], { 75.0f, 0.0f }), threats) == -1);

    std::vector<Plan> const shortWalk = Plans({ -62.0f, 0.0f }, { 72.0f, 0.0f }, { { 5.0f, 0.0f, 66.0f, 1 } }, 3);
    for (Plan const& plan : shortWalk)
        REQUIRE(plan.Blocked);          // three waypoints cannot get round a disk this size
}

TEST_CASE("BotPullApproach: Den of Nalorakk gather leg round Spirit of Hunger 11000565", "[BotPullApproach]")
{
    // The gather leg from Thornclaw Gatherer 11000594 to Curious Yearling 11000608, with Spirit of Hunger 11000565 on its
    // patrol node (4162.1, -5090.8): aggro radius about 20 yd plus the gather margin.
    Point const from{ 4145.5f, -5071.8f };
    Point const to{ 4160.0f, -5153.5f };
    std::vector<Threat> const threats = { { 4162.13f, -5090.81f, 23.0f, 11000565 } };
    REQUIRE(FirstOnSegment(from, to, threats) == 0);
    std::vector<Plan> const plans = Plans(from, to, threats);
    REQUIRE_FALSE(plans.empty());
    REQUIRE_FALSE(plans[0].Blocked);
    REQUIRE_FALSE(plans[0].Waypoints.empty());
    REQUIRE(FirstOnWalk(from, Walk(plans[0], to), threats) == -1);
    // It goes round the west side, away from the patrol.
    REQUIRE(plans[0].Waypoints.front().first < 4162.13f);

    // On its spawn node (4167.0, -5071.4) the Spirit's disk holds the Gatherer: no way round until it walks on.
    std::vector<Threat> const atSpawn = { { 4166.99f, -5071.39f, 23.0f, 11000565 } };
    std::vector<Plan> const held = Plans({ 4195.0f, -5062.0f }, from, atSpawn);
    for (Plan const& plan : held)
        REQUIRE(plan.Blocked);
}

TEST_CASE("BotPullApproach::GatherOrder draws group by group, nearest first", "[BotPullApproach]")
{
    // Den of Nalorakk route pulls 10, 11 and 12 (guide chain 21): the reference draws pull 10, then 11, then 12.
    std::vector<Stop> const stops = {
        { 4145.5f, -5071.8f, 12 },  // 0 Thornclaw Gatherer 11000594
        { 4160.0f, -5153.5f, 11 },  // 1 Curious Yearling 11000608
        { 4193.2f, -5058.1f, 10 },  // 2 Thornclaw Gatherer 11000529
        { 4189.5f, -5060.7f, 10 },  // 3 Earthwhisper Tender 11000535
        { 4199.9f, -5065.2f, 10 },  // 4 Curious Yearling 11000530
        { 4138.3f, -5069.8f, 12 },  // 5 Earthwhisper Tender 11000600
        { 4164.9f, -5152.7f, 11 },  // 6 Territorial Matriarch 11000619
    };
    std::vector<uint32> const order = GatherOrder({ 4230.0f, -5050.0f }, stops);
    REQUIRE(order == std::vector<uint32>{ 4, 2, 3, 6, 1, 0, 5 });

    // One group: the walk goes nearest first from where it stands.
    std::vector<Stop> const one = { { 10.0f, 0.0f, 0 }, { 2.0f, 0.0f, 0 }, { 5.0f, 0.0f, 0 } };
    REQUIRE(GatherOrder({ 0.0f, 0.0f }, one) == std::vector<uint32>{ 1, 2, 0 });
    REQUIRE(GatherOrder({ 0.0f, 0.0f }, {}).empty());
}

TEST_CASE("BotPullApproach::FirstOnWalk checks every leg of a walk", "[BotPullApproach]")
{
    std::vector<Threat> const threats = { { 50.0f, 50.0f, 10.0f, 1 } };
    REQUIRE(FirstOnWalk({ 0.0f, 0.0f }, { { 100.0f, 0.0f } }, threats) == -1);
    REQUIRE(FirstOnWalk({ 0.0f, 0.0f }, { { 100.0f, 0.0f }, { 0.0f, 100.0f } }, threats) == 0);
    REQUIRE(FirstOnWalk({ 0.0f, 0.0f }, {}, threats) == -1);
}
