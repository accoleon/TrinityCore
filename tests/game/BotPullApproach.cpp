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
#include "BotWayRules.h"
#include <algorithm>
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

TEST_CASE("BotPullApproach::StackSpots offers the near side's closest ring first and every ring", "[BotPullApproach]")
{
    std::vector<Point> const spots = StackSpots({ 12.0f, 0.0f }, { 0.0f, 0.0f }, { 2.5f, 4.0f, 5.5f, 7.0f });
    REQUIRE(spots.size() == 64);
    REQUIRE(std::fabs(spots.front().first - 2.5f) < 0.01f);
    REQUIRE(std::fabs(spots.front().second) < 0.01f);
    std::size_t outer = 0;
    for (Point const& spot : spots)
    {
        float const yd = std::hypot(spot.first, spot.second);
        REQUIRE(yd > 2.4f);
        REQUIRE(yd < 7.1f);
        outer += yd > 6.9f ? 1 : 0;
    }
    REQUIRE(outer == 16);
}

TEST_CASE("BotPullApproach::StackSpots takes a wide ring beside or past the enemy", "[BotPullApproach]")
{
    // On the near side of a wide ring the pack stays behind the tank, away from the enemy.
    Point const wide = StackSpots({ 12.0f, 0.0f }, { 0.0f, 0.0f }, { 7.0f }).front();
    REQUIRE(wide.first < 3.0f);
    Point const close = StackSpots({ 12.0f, 0.0f }, { 0.0f, 0.0f }, { 4.0f }).front();
    REQUIRE(std::fabs(close.first - 4.0f) < 0.01f);
}

TEST_CASE("BotPullApproach::StackSteps goes straight first, then turned, always nearer", "[BotPullApproach]")
{
    std::vector<Point> const steps = StackSteps({ 0.0f, 0.0f }, { 10.0f, 0.0f }, 3.0f);
    REQUIRE(steps.size() == 7);
    REQUIRE(std::fabs(steps.front().first - 3.0f) < 0.01f);
    for (Point const& step : steps)
        REQUIRE(std::hypot(10.0f - step.first, step.second) < 10.0f);
    // The last step ends on the spot; no step where the tank already stands on it.
    REQUIRE(std::fabs(StackSteps({ 9.0f, 0.0f }, { 10.0f, 0.0f }, 3.0f).front().first - 10.0f) < 0.01f);
    REQUIRE(StackSteps({ 10.0f, 0.0f }, { 10.0f, 0.0f }, 3.0f).empty());
}

TEST_CASE("Pull approach: a way back from an errand goes round a pack beside it", "[botpullapproach]")
{
    // Den of Nalorakk: from the Food Offering to the tank past the Keen-Eyed Strikers at (4215, -5150).
    BotPullApproach::Point const from{ 4248.0f, -5210.0f }, to{ 4207.0f, -5020.0f };
    std::vector<BotPullApproach::Threat> const pack{ { 4215.0f, -5150.0f, 20.0f, 1 } };
    REQUIRE(BotPullApproach::FirstOnSegment(from, { 4225.0f, -5147.0f }, pack) == 0);
    std::vector<BotPullApproach::Plan> const plans = BotPullApproach::Plans(from, to, pack);
    REQUIRE_FALSE(plans.empty());
    REQUIRE_FALSE(plans.front().Blocked);
    CHECK(BotPullApproach::FirstOnWalk(from, plans.front().Waypoints, pack) == -1);
    CHECK(plans.front().Length < 230.0f);
}

TEST_CASE("Pull approach: the walk back to the stand ends at a ground area on it", "[botpullapproach]")
{
    // Den of Nalorakk's first stand, a Rotten Ground pool on its spot: the puller 6 yd short of it.
    BotPullApproach::Point const stand{ 4303.0f, -5033.0f }, tank{ 4297.0f, -5036.0f };
    std::vector<BotPullApproach::Threat> const onStand{ { 4303.1f, -5033.0f, 4.0f, 0 } };
    CHECK(BotPullApproach::EndsAtGround(tank, stand, onStand));
    // Inside the pool, and a pool across the way.
    CHECK(BotPullApproach::EndsAtGround({ 4300.0f, -5034.0f }, stand, onStand));
    CHECK(BotPullApproach::EndsAtGround({ 4293.0f, -5043.0f }, stand, { { 4299.0f, -5038.0f, 4.0f, 0 } }));
    // No pool, or one beside the way.
    CHECK_FALSE(BotPullApproach::EndsAtGround(tank, stand, {}));
    CHECK_FALSE(BotPullApproach::EndsAtGround(tank, stand, { { 4290.0f, -5020.0f, 4.0f, 0 } }));
}

TEST_CASE("Pull approach: the packs of a gather go in the order of the shortest walk to the stand", "[botpullapproach]")
{
    // Den of Nalorakk's first gather at +20: the +20 to +25 reference Guardians draw the north-west and west packs before the
    // corridor's, then walk south to the stand.
    std::vector<BotPullApproach::Stop> const stops =
    {
        { 4347.1f, -5012.5f, 0, 1 }, { 4339.4f, -5022.9f, 0, 1 },     // 0: the corridor's north pack, one linked group
        { 4299.3f, -5045.4f, 0 }, { 4298.3f, -5039.4f, 0 },     // 2: the Tenders
        { 4315.0f, -5068.4f, 0 }, { 4317.1f, -5064.7f, 0 },     // 4: the corridor's middle pack
        { 4262.0f, -5052.5f, 0 }, { 4257.2f, -5047.6f, 0 }, { 4259.0f, -5051.4f, 0 },   // 6: the west pack
        { 4272.0f, -5002.8f, 0 }, { 4262.9f, -5003.3f, 0 },     // 9: the north-west pack
        { 4315.2f, -5117.1f, 0 }, { 4311.3f, -5120.0f, 0 },     // 11: the south pack
    };
    BotPullApproach::Point const from{ 4349.8f, -4951.1f }, stand{ 4305.5f, -5115.0f };
    auto const firsts = [](std::vector<std::vector<uint32>> const& packs)
    {
        std::vector<uint32> out;
        for (std::vector<uint32> const& pack : packs)
            out.push_back(*std::min_element(pack.begin(), pack.end()));
        return out;
    };
    // The nearest pack each time goes south first and walks back north.
    CHECK(firsts(BotPullApproach::GatherPacks(from, stops, 10.0f)) == std::vector<uint32>{ 0, 2, 4, 11, 6, 9 });
    CHECK(firsts(BotPullApproach::GatherPacks(from, stops, 10.0f, &stand)) == std::vector<uint32>{ 0, 9, 6, 2, 4, 11 });
    // Every creature once, and the groups stay in their order.
    std::vector<BotPullApproach::Stop> grouped = stops;
    grouped[0].Group = grouped[1].Group = 1;
    std::vector<std::vector<uint32>> const packs = BotPullApproach::GatherPacks(from, grouped, 10.0f, &stand);
    std::size_t n = 0;
    for (std::vector<uint32> const& pack : packs)
        n += pack.size();
    CHECK(n == stops.size());
    CHECK(firsts(packs).back() == 0);
}

TEST_CASE("Pull approach: the shortest walk keeps an order that is as short", "[botpullapproach]")
{
    std::vector<BotPullApproach::Point> const square = { { 0.0f, 10.0f }, { 10.0f, 10.0f }, { 10.0f, 0.0f } };
    CHECK(BotPullApproach::ShortestWalk({ 0.0f, 0.0f }, square, { 0.0f, 0.0f }) == std::vector<uint32>{ 0, 1, 2 });
    CHECK(BotPullApproach::ShortestWalk({ 0.0f, 0.0f }, {}, { 0.0f, 0.0f }).empty());
    CHECK(BotPullApproach::ShortestWalk({ 0.0f, 0.0f }, { { 100.0f, 0.0f }, { 20.0f, 0.0f } }, { 120.0f, 0.0f }) == std::vector<uint32>{ 1, 0 });
}

TEST_CASE("Pull approach: the members close on the stand no earlier than the puller", "[botpullapproach]")
{
    using BotPullApproach::SecToStand;
    auto const close = [](float pullerYd, float pullerSpeed, std::vector<float> yards)
    {
        for (float& yd : yards)
            yd = SecToStand(yd, 7.0f);
        return BotPullApproach::MembersClose(SecToStand(pullerYd, pullerSpeed), yards);
    };
    // The puller still draws the south pack 98 yd off: the members 24 to 40 yd from the stand wait.
    CHECK_FALSE(close(98.0f, 7.0f, { 24.0f, 30.0f, 40.0f }));
    // At the same speed they leave when it is as near as the nearest of them; a faster one is there as soon from farther off.
    CHECK_FALSE(close(26.0f, 7.0f, { 24.0f, 30.0f, 40.0f }));
    CHECK(close(24.0f, 7.0f, { 24.0f, 30.0f, 40.0f }));
    CHECK(close(35.0f, 14.0f, { 24.0f, 30.0f, 40.0f }));
    // A member already on the spot does not hold the others back once the puller is there.
    CHECK_FALSE(close(20.0f, 7.0f, { 1.0f, 30.0f }));
    CHECK(close(12.0f, 7.0f, { 1.0f, 30.0f }));
    CHECK(close(50.0f, 7.0f, {}));
    // Each goes by its own time: the one 45 yd off leaves while the one beside the stand still waits.
    CHECK(BotPullApproach::MemberCloses(SecToStand(62.0f, 14.0f), SecToStand(45.0f, 7.0f)));
    CHECK_FALSE(BotPullApproach::MemberCloses(SecToStand(62.0f, 14.0f), SecToStand(10.0f, 7.0f)));
}

TEST_CASE("Pull approach: the members keep out of the way of a pack that comes back, and follow one that does not", "[botpullapproach]")
{
    CHECK(BotPullApproach::DrawnKeepYd(87.0f) == BotPullApproach::DRAWN_BACK_YD);
    CHECK(BotPullApproach::DrawnKeepYd(26.0f) == BotPullApproach::DRAWN_BACK_YD);
    CHECK(BotPullApproach::DrawnKeepYd(8.0f) == BotPullApproach::DRAWN_FOLLOW_YD);
}

TEST_CASE("Pull approach: a stand stays while the summoner is run to it before it summons", "[botpullapproach]")
{
    using BotPullApproach::Point;
    // 3.5 s at 8 yd/s and 5 yd of a melee strike's reach.
    float const reach = BotPullApproach::BroughtYd(3.5f, 8.0f);
    CHECK(reach == 33.0f);
    CHECK(BotPullApproach::BroughtYd(0.0f, 8.0f) == 0.0f);
    Point const stand{ 0.0f, 0.0f };
    CHECK(BotPullApproach::SummonerStand(stand, { 0.0f, -31.0f }, reach) == stand);
    // Too far: the point of its run nearest the stand, no farther.
    Point const moved = BotPullApproach::SummonerStand(stand, { 0.0f, -90.0f }, reach);
    CHECK(moved.first == 0.0f);
    CHECK(std::fabs(moved.second + 57.0f) < 0.01f);
    CHECK(BotPullApproach::SummonerStand(stand, stand, 0.0f) == stand);
    // A stand with tag creatures keeps within the tagger's reach of its place; one that would leave the summoner far short of it moves whole.
    CHECK(BotPullApproach::TaggedStand({ 0.0f, 0.0f }, { 0.0f, -20.0f }) == Point(0.0f, -20.0f));
    Point const tagged = BotPullApproach::TaggedStand({ 0.0f, 0.0f }, { 0.0f, -40.0f });
    CHECK(std::fabs(tagged.second + BotPullApproach::TAGGED_MOVE_YD) < 0.01f);
    CHECK(BotPullApproach::TaggedStand({ 0.0f, 0.0f }, { 0.0f, -88.0f }) == Point(0.0f, -88.0f));
}

TEST_CASE("Pull approach: a pack before the stand is no pack of the stand", "[botpullapproach]")
{
    // Beside the stand and behind it: drawn last. 15 yd before it on the puller's way: drawn in passing. Far from it: any pack.
    CHECK(BotPullApproach::StandOwn(12.0f, 20.0f, 98.0f, 100.0f));
    CHECK(BotPullApproach::StandOwn(12.0f, 20.0f, 112.0f, 100.0f));
    CHECK_FALSE(BotPullApproach::StandOwn(15.0f, 20.0f, 85.0f, 100.0f));
    CHECK_FALSE(BotPullApproach::StandOwn(21.0f, 20.0f, 100.0f, 100.0f));
    CHECK(BotPullApproach::StandPackLast(true, true));      // the pack at a `Tank` stand's place
    CHECK(BotPullApproach::StandPackLast(false, false));    // a `Party` stand on the guide's own route
    CHECK_FALSE(BotPullApproach::StandPackLast(false, true));
}

TEST_CASE("Pull approach: the walk over the packs ends at the last of them", "[botpullapproach]")
{
    CHECK(BotPullApproach::DrawWalkYd({ 0.0f, 0.0f }, {}, 10.0f, { 0.0f, 0.0f }) == 0.0f);
    // Two packs on a line away from the stand: 50 yd to the nearest creature of the farther one, whose second stands 5 yd on.
    CHECK(std::fabs(BotPullApproach::DrawWalkYd({ 0.0f, 0.0f }, { { 20.0f, 0.0f, 0, 0 }, { 50.0f, 0.0f, 0, 0 }, { 55.0f, 0.0f, 0, 0 } }, 10.0f, { 60.0f, 0.0f }, 0.0f) - 50.0f) < 0.01f);
    // Drawn from 16 yd off: 4 yd to the first, 30 yd on to the second, and nothing for one in reach on the way.
    CHECK(std::fabs(BotPullApproach::DrawWalkYd({ 0.0f, 0.0f }, { { 20.0f, 0.0f, 0, 0 }, { 50.0f, 0.0f, 0, 0 } }, 10.0f, { 60.0f, 0.0f }) - 34.0f) < 0.01f);
}

TEST_CASE("Pull approach: a member leaves for the stand while the puller still draws, to arrive with it", "[botpullapproach]")
{
    using BotPullApproach::DrawSec;
    // 70 yd to where it draws the last pack, 58 yd back into the ring round the stand, at 10.5 yd a second.
    float const sec = DrawSec({ 0.0f, 0.0f }, { { 100.0f, 0.0f } }, { 0.0f, 0.0f }, 7.0f);
    CHECK(std::fabs(sec - (70.0f + 58.0f) / 10.5f) < 0.01f);
    // Nothing left to draw: the way to the stand.
    CHECK(std::fabs(DrawSec({ 33.0f, 0.0f }, {}, { 0.0f, 0.0f }, 7.0f) - 2.0f) < 0.01f);
    // 75 yd from the stand a member's 9 s are fewer than the puller's 12.2; once it has 9 left, the member goes.
    CHECK_FALSE(BotPullApproach::MemberCloses(sec, BotPullApproach::SecToStand(75.0f, 7.0f)));
    CHECK(BotPullApproach::MemberCloses(8.9f, BotPullApproach::SecToStand(75.0f, 7.0f)));
    // Creatures left 100 yd out, the puller 2 s from the stand: it may stop for its health at any of them.
    CHECK(std::fabs(BotPullApproach::StandSec(12.0f, 2.0f) - 4.0f) < 0.01f);
    CHECK(std::fabs(BotPullApproach::StandSec(3.0f, 2.0f) - 3.0f) < 0.01f);
}

TEST_CASE("BotPullApproach: a walk goes on through a small ground area", "[bots][BotPullApproach]")
{
    CHECK(BotPullApproach::WalksThrough(4.0f, 7.0f));      // Rotten Ground as it lands
    CHECK(BotPullApproach::WalksThrough(2.5f, 7.0f));      // the area it leaves
    CHECK_FALSE(BotPullApproach::WalksThrough(8.0f, 7.0f));
    CHECK_FALSE(BotPullApproach::WalksThrough(2.5f, 0.0f));

    CHECK(BotPullApproach::MemberWalksThrough(false, false, 12.0f, 4.0f, 1.5f, 7.0f));
    CHECK_FALSE(BotPullApproach::MemberWalksThrough(true, false, 12.0f, 4.0f, 1.5f, 7.0f));     // it brings a caster into the stack
    CHECK_FALSE(BotPullApproach::MemberWalksThrough(false, true, 12.0f, 4.0f, 1.5f, 7.0f));     // it stands at its wait point
    CHECK_FALSE(BotPullApproach::MemberWalksThrough(false, false, 5.0f, 4.0f, 1.5f, 7.0f));     // the area covers the wait point
}

TEST_CASE("Pull approach: a member's escape from ground is not taken for its walk to the wait point", "[botpullapproach]")
{
    CHECK(BotPullApproach::WalkLeavesGround(false, false));
    CHECK_FALSE(BotPullApproach::WalkLeavesGround(true, false));
    CHECK(BotPullApproach::WalkLeavesGround(true, true));
}

namespace
{
    /// Open ground.
    bool Flat(Point, Floor const&, Point, Floor& end)
    {
        end.Z = 0.0f;
        return true;
    }

    std::vector<Point> Walk(RoundWay const& way, Point to)
    {
        std::vector<Point> walk;
        for (WalkPoint const& point : way.Waypoints)
            walk.push_back({ point.X, point.Y });
        walk.push_back(to);
        return walk;
    }
}

TEST_CASE("BotPullApproach::Round finds the gap between two packs", "[BotPullApproach]")
{
    // The Den of Nalorakk after shelter 4: two Glacial Revenants and a Terra Rumbler stand on the straight way to the next pull,
    // two more Revenants walk 40 yd to the west; between them lies a gap of 9 yd.
    std::vector<Threat> const threats = {
        { 4512.0f, -5488.0f, 15.6f, 67 }, { 4502.0f, -5487.0f, 15.6f, 68 }, { 4510.0f, -5476.0f, 15.6f, 66 },
        { 4458.0f, -5487.0f, 15.6f, 70 }, { 4454.0f, -5487.0f, 15.6f, 69 },
    };
    Point const from{ 4500.0f, -5531.0f };
    Point const to{ 4491.0f, -5412.0f };
    REQUIRE(FirstOnSegment(from, to, threats) >= 0);
    RoundWay const way = Round(from, 0.0f, to, threats, Flat);
    REQUIRE(way.Found);
    REQUIRE_FALSE(way.Waypoints.empty());
    REQUIRE(FirstOnWalk(from, Walk(way, to), threats) == -1);
    REQUIRE(way.Length < 140.0f);
    for (WalkPoint const& point : way.Waypoints)
        REQUIRE(OutsideEvery({ point.X, point.Y }, threats));
}

TEST_CASE("BotPullApproach::Round keeps to the floor and names the creatures that close every way", "[BotPullApproach]")
{
    // A hall 40 yd wide with a creature in its middle: 11 yd are free on each side of a 9 yd disk, none beside a 25 yd one.
    FloorStep const hall = [](Point, Floor const&, Point to, Floor& end)
    {
        end.Z = 0.0f;
        return std::fabs(to.second) <= 20.0f;
    };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 90.0f, 0.0f };
    RoundWay const open = Round(from, 0.0f, to, { { 45.0f, 0.0f, 9.0f, 1 } }, hall);
    REQUIRE(open.Found);
    for (WalkPoint const& point : open.Waypoints)
        REQUIRE(std::fabs(point.Y) <= 20.0f);
    std::vector<Threat> const wide = { { 45.0f, 0.0f, 25.0f, 1 }, { 45.0f, 60.0f, 10.0f, 2 } };
    REQUIRE_FALSE(Round(from, 0.0f, to, wide, hall).Found);
    RoundConfig config;
    config.InsideCost = 6.0f;
    RoundWay const through = Round(from, 0.0f, to, wide, hall, config);
    REQUIRE(through.Found);
    REQUIRE(through.Entered == std::vector<uint32>{ 0 });
}

TEST_CASE("BotPullApproach::Round leads over a drop and never back up", "[BotPullApproach]")
{
    // Two floors 12 yd apart in height, the edge at x 50 and the lower rim at x 58; nothing joins them.
    FloorStep const floors = [](Point from, Floor const&, Point to, Floor& end)
    {
        end.Z = to.first <= 50.0f ? 100.0f : 88.0f;
        return (from.first <= 50.0f && to.first <= 50.0f) || (from.first >= 58.0f && to.first >= 58.0f);
    };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 90.0f, 0.0f };
    REQUIRE_FALSE(Round(from, 100.0f, to, {}, floors).Found);
    RoundConfig config;
    config.Drops = { { { 50.0f, 10.0f, 100.0f }, { 59.0f, 10.0f, 88.0f } } };
    RoundWay const way = Round(from, 100.0f, to, {}, floors, config);
    REQUIRE(way.Found);
    REQUIRE(way.Waypoints.size() == 2);
    CHECK(way.Waypoints[0].X == 50.0f);
    CHECK(way.Waypoints[0].Z == 100.0f);
    CHECK(way.Waypoints[1].X == 59.0f);
    CHECK(way.Waypoints[1].Z == 88.0f);
    CHECK(way.Length == Catch::Approx(std::hypot(50.0f, 10.0f) + 9.0f + std::hypot(31.0f, 10.0f)));
    REQUIRE_FALSE(Round(to, 88.0f, from, {}, floors, config).Found);
    // The way to the edge keeps out of a disk before it, the one after the landing out of a disk behind it; one over the landing shuts it.
    std::vector<Threat> const beside = { { 25.0f, 3.0f, 8.0f, 1 }, { 75.0f, 6.0f, 9.0f, 2 } };
    RoundWay const round = Round(from, 100.0f, to, beside, floors, config);
    REQUIRE(round.Found);
    CHECK(FirstOnWalk(from, Walk(round, to), beside) == -1);
    REQUIRE_FALSE(Round(from, 100.0f, to, { { 62.0f, 12.0f, 8.0f, 1 } }, floors, config).Found);
    // Such a creature is named as what the cheapest way wakes.
    config.InsideCost = 6.0f;
    REQUIRE(Round(from, 100.0f, to, { { 62.0f, 12.0f, 8.0f, 1 } }, floors, config).Entered == std::vector<uint32>{ 0 });
    config.InsideCost = 0.0f;
    // A way that ends short of its destination ends past the drop as well.
    config.ReachYd = 15.0f;
    RoundWay const near = Round(from, 100.0f, to, {}, floors, config);
    REQUIRE(near.Found);
    REQUIRE(near.Waypoints.size() == 3);
    CHECK(near.Waypoints.back().Z == 88.0f);
}

TEST_CASE("BotPullApproach::Eased lets a walk leave a creature and reach one", "[BotPullApproach]")
{
    std::vector<Threat> const threats = { { 0.0f, 0.0f, 15.0f, 1 }, { 100.0f, 10.0f, 15.0f, 2 }, { 100.0f, -6.0f, 15.0f, 3 }, { 50.0f, 0.0f, 15.0f, 4 } };
    std::vector<Threat> const eased = Eased(threats, { 8.0f, 8.0f, 8.0f, 8.0f }, { 12.0f, 0.0f }, { 100.0f, 0.0f });
    REQUIRE(eased[0].Radius == Catch::Approx(9.0f));    // 3 yd nearer to the one it starts beside, outside its aggro radius
    REQUIRE(eased[1].Radius == Catch::Approx(9.5f));    // the destination lies outside this one's aggro radius
    REQUIRE(eased[2].Radius == Catch::Approx(8.0f));    // and inside this one's: it closes the way
    REQUIRE(eased[3].Radius == Catch::Approx(15.0f));
    // Inside its aggro radius the walk comes no nearer.
    REQUIRE(Eased({ { 0.0f, 0.0f, 15.0f, 1 } }, { 8.0f }, { 5.0f, 0.0f }, { 100.0f, 0.0f })[0].Radius == Catch::Approx(4.5f));
}

TEST_CASE("BotPullApproach::Round ends where the creature notices the puller", "[BotPullApproach]")
{
    // The creature stands beside one the route leaves alone: no walk reaches it, but it notices the puller 15.5 yd away.
    std::vector<Threat> const threats = { { 100.0f, 12.0f, 18.5f, 1 } };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 100.0f, 0.0f };
    REQUIRE_FALSE(Round(from, 0.0f, to, threats, Flat).Found);
    RoundConfig config;
    config.ReachYd = 15.5f;
    RoundWay const way = Round(from, 0.0f, to, threats, Flat, config);
    REQUIRE(way.Found);
    REQUIRE_FALSE(way.Waypoints.empty());
    Point const end{ way.Waypoints.back().X, way.Waypoints.back().Y };
    REQUIRE(std::hypot(end.first - to.first, end.second - to.second) <= 15.5f);
    REQUIRE(OutsideEvery(end, threats));
    std::vector<Point> walk;
    for (WalkPoint const& point : way.Waypoints)
        walk.push_back({ point.X, point.Y });
    REQUIRE(FirstOnWalk(from, walk, threats) == -1);
    // A place the creature is not seen from ends no way.
    config.Sees = [](Point at, Floor const&) { return at.first >= 90.0f; };
    RoundWay const seen = Round(from, 0.0f, to, threats, Flat, config);
    REQUIRE(seen.Found);
    REQUIRE(seen.Waypoints.back().X >= 90.0f);
    // Already there: no waypoint.
    config.Sees = {};
    RoundWay const here = Round({ 88.0f, 0.0f }, 0.0f, to, {}, Flat, config);
    REQUIRE(here.Found);
    REQUIRE(here.Waypoints.empty());
}

TEST_CASE("BotPullApproach::Round asks the floor about once a cell, also when no way exists", "[BotPullApproach]")
{
    // A wall across the whole ground: every cell before it is searched.
    FloorStep const walled = [](Point, Floor const&, Point to, Floor& end)
    {
        end.Z = 0.0f;
        return to.first < 60.0f;
    };
    RoundWay const way = Round({ 0.0f, 0.0f }, 0.0f, { 120.0f, 0.0f }, {}, walled);
    REQUIRE_FALSE(way.Found);
    uint32 const cells = (210 / 3 + 1) * (90 / 3 + 1);
    REQUIRE(way.Steps > 0);
    REQUIRE(way.Steps < cells);
    RoundConfig bound;
    bound.MaxSteps = 100;
    RoundWay const stopped = Round({ 0.0f, 0.0f }, 0.0f, { 120.0f, 0.0f }, {}, walled, bound);
    REQUIRE_FALSE(stopped.Found);
    REQUIRE(stopped.Steps == 101);
    // A cell whose nearest step fails is reached by another one.
    FloorStep const step = [](Point from, Floor const&, Point to, Floor& end)
    {
        end.Z = 0.0f;
        return !(from.first < 29.0f && to.first >= 29.0f && std::fabs(from.second) < 5.0f);
    };
    REQUIRE(Round({ 0.0f, 0.0f }, 0.0f, { 60.0f, 0.0f }, {}, step).Found);
}

TEST_CASE("BotPullApproach::TriesFree: a failed search that names no creature asks for the least margin's own way", "[BotPullApproach]")
{
    CHECK(TriesFree(true, false));
    CHECK_FALSE(TriesFree(false, false));   // its cheapest way wakes a creature: that one closes the way
    CHECK_FALSE(TriesFree(true, true));     // the pathfinder's walk came to one
}

TEST_CASE("BotPullApproach::AtClosedWay", "[BotPullApproach]")
{
    // own first, gather, joins, fights, another leg, roams
    CHECK(AtClosedWay(true, true, false, true, true, false) == ClosedWay::DrawFirst);
    CHECK(AtClosedWay(true, false, false, false, false, false) == ClosedWay::DrawFirst);
    CHECK(AtClosedWay(false, true, true, true, true, false) == ClosedWay::TakeAlong);
    CHECK(AtClosedWay(false, true, true, false, false, true) == ClosedWay::TakeAlong);
    CHECK(AtClosedWay(false, true, false, true, true, false) == ClosedWay::Defer);
    CHECK(AtClosedWay(false, true, false, true, false, true) == ClosedWay::Hold);
    CHECK(AtClosedWay(false, true, false, true, false, false) == ClosedWay::Leave);
    CHECK(AtClosedWay(false, true, false, false, true, false) == ClosedWay::PullFirst);
    CHECK(AtClosedWay(false, false, false, true, false, false) == ClosedWay::PullFirst);
}

TEST_CASE("BotPullApproach::Spared keeps the spare from a creature the walk starts beside", "[BotPullApproach]")
{
    Point const from{ 0.0f, 0.0f };
    Point const to{ 60.0f, 0.0f };
    // Started 18 yd from a creature with a disk of 19.5: eased to its own aggro radius, not to the start's distance.
    std::vector<Threat> const eased = Eased({ { 18.0f, 0.0f, 19.5f, 1 } }, { 16.5f }, from, to);
    REQUIRE(eased[0].Radius == Catch::Approx(16.5f));
    REQUIRE(Spared(eased, 0.75f, from, to)[0].Radius == Catch::Approx(17.25f));
    // The spare never covers the start or the end, and never narrows a disk.
    REQUIRE(Spared({ { 17.0f, 0.0f, 16.5f, 1 } }, 0.75f, from, to)[0].Radius == Catch::Approx(16.9f));
    REQUIRE(Spared({ { 60.0f, 17.0f, 16.5f, 1 } }, 0.75f, from, to)[0].Radius == Catch::Approx(16.9f));
    REQUIRE(Spared({ { 5.0f, 0.0f, 16.5f, 1 } }, 0.75f, from, to)[0].Radius == Catch::Approx(16.5f));
    RoundWay const way = Round(from, 0.0f, to, Spared(eased, 0.75f, from, to), Flat);
    REQUIRE(way.Found);
    std::vector<Point> walk;
    for (WalkPoint const& point : way.Waypoints)
        walk.push_back({ point.X, point.Y });
    walk.push_back(to);
    REQUIRE(FirstOnWalk(from, walk, eased) == -1);
}

TEST_CASE("BotPullApproach::KeptMargin lets the pathfinder's walk stray into the margin, not into the aggro radius", "[BotPullApproach]")
{
    float const aggro = 16.5f;
    auto const disk = [&](float margin) { return std::vector<Threat>{ { 14.0f, aggro + 2.75f, aggro + margin, 1 } }; };
    Point const from{ 0.0f, 0.0f };
    // The searched line passes with the margin and the spare; the walk bends 1.4 yd towards the creature.
    REQUIRE(FirstOnWalk(from, { { 28.0f, 0.0f } }, disk(2.0f)) == -1);
    std::vector<Point> const bent = { { 14.0f, 1.4f }, { 28.0f, 0.0f } };
    REQUIRE(FirstOnWalk(from, bent, disk(2.0f)) == 0);
    REQUIRE(FirstOnWalk(from, bent, disk(KeptMargin(2.0f))) == -1);
    std::vector<Point> const cut = { { 14.0f, 3.0f }, { 28.0f, 0.0f } };
    REQUIRE(FirstOnWalk(from, cut, disk(KeptMargin(2.0f))) == 0);
}

TEST_CASE("BotPullApproach::Round takes a nearer waypoint where the pathfinder's walk strays", "[BotPullApproach]")
{
    std::vector<Threat> const threats = { { 60.0f, 0.0f, 18.5f, 1 } };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 120.0f, 0.0f };
    RoundConfig config;
    uint32 asked = 0;
    // A leg over 20 yd bends into the margin.
    config.Walks = [&](Point a, Floor const&, Point b, Floor const&) { ++asked; return std::hypot(b.first - a.first, b.second - a.second) <= 20.0f; };
    RoundWay const whole = Round(from, 0.0f, to, threats, Flat);
    RoundWay const way = Round(from, 0.0f, to, threats, Flat, config);
    REQUIRE(whole.Found);
    REQUIRE(way.Found);
    REQUIRE(way.Waypoints.size() > whole.Waypoints.size());
    Point cur = from;
    std::vector<Point> walk;
    for (WalkPoint const& point : way.Waypoints)
    {
        REQUIRE(std::hypot(point.X - cur.first, point.Y - cur.second) <= 20.0f);
        cur = { point.X, point.Y };
        walk.push_back(cur);
    }
    walk.push_back(to);
    REQUIRE(FirstOnWalk(from, walk, threats) == -1);
    REQUIRE(asked < 60);
    // A walk that never holds still ends the search.
    config.Walks = [](Point, Floor const&, Point, Floor const&) { return false; };
    REQUIRE(Round(from, 0.0f, to, threats, Flat, config).Found);
}

TEST_CASE("BotPullApproach: a gather's draw stops on the puller's health, later with only the summoner left", "[bots][BotPullApproach]")
{
    REQUIRE(StopsDraw(44.0f, -1.0f));
    REQUIRE_FALSE(StopsDraw(46.0f, -1.0f));
    // The stops of the +24 first gather with the Spirit of Hunger left, 41 and 53 yards away.
    REQUIRE_FALSE(StopsDraw(43.6f, 53.0f));
    REQUIRE_FALSE(StopsDraw(37.6f, 40.7f));
    REQUIRE(StopsDraw(20.0f, 30.0f));
    REQUIRE(StopsDraw(40.0f, 90.0f));
}

TEST_CASE("BotPullApproach: a short fall of the puller's health does not end its draw", "[bots][BotPullApproach]")
{
    // Two hits of a pack on the run, healed within the next second.
    REQUIRE_FALSE(EndsDraw(34.0f, -1.0f, 0));
    REQUIRE_FALSE(EndsDraw(42.0f, -1.0f, STOP_HOLD_MS - 1));
    REQUIRE(EndsDraw(42.0f, -1.0f, STOP_HOLD_MS));
    // Near death it ends at once, and with health to spare never.
    REQUIRE(EndsDraw(24.0f, -1.0f, 0));
    REQUIRE_FALSE(EndsDraw(46.0f, -1.0f, 60000));
    // The summoner is drawn on low health as before.
    REQUIRE_FALSE(EndsDraw(37.6f, 40.7f, 5000));
    REQUIRE(EndsDraw(20.0f, 30.0f, 0));
}

TEST_CASE("BotPullApproach: creatures that join a gather end its draw when the fight with the rest of it is not lived through", "[bots][BotPullApproach]")
{
    // Three Keen-Eyed Strikers beside The Hoardmonger's gather at +24 with its second pack still to draw, and a Spirit of Hunger with them.
    REQUIRE_FALSE(StopsForJoined(3, 3, 0.5, 0.14, 0.25));
    REQUIRE(StopsForJoined(4, 3, 0.5, 0.32, 0.25));
    // Nothing is left to leave out, or nobody joined: a gather taken past the limit on purpose goes on.
    REQUIRE_FALSE(StopsForJoined(4, 0, 0.5, 0.32, 0.25));
    REQUIRE_FALSE(StopsForJoined(0, 3, 0.5, 0.60, 0.25));
    // No fight was projected.
    REQUIRE_FALSE(StopsForJoined(3, 3, 0.5, -1.0, 0.25));
    // One stray creature at a whole gather, and two that are nearly dead.
    REQUIRE_FALSE(StopsForJoined(1, 6, 0.07, 0.99, 0.25));
    REQUIRE_FALSE(StopsForJoined(2, 9, 0.005, 1.0, 0.25));
}

TEST_CASE("BotPullApproach: a gather nothing is drawn of ends where its puller meets another creature", "[bots][BotPullApproach]")
{
    REQUIRE(JoinedEndsGather(true, false));
    // With creatures drawn the puller brings them to its stand; a creature the party takes along ends nothing.
    REQUIRE_FALSE(JoinedEndsGather(true, true));
    REQUIRE_FALSE(JoinedEndsGather(false, false));
}

TEST_CASE("BotPullApproach: drawn creatures that run to the puller close no way", "[bots][BotPullApproach]")
{
    // A passage 16 yd wide with the drawn pack in it, on its way to the puller: none round it, a straight one once it is left out.
    Point const from{ 0.0f, 0.0f };
    Point const to{ 60.0f, 0.0f };
    FloorStep const passage = [](Point, Floor const& at, Point end, Floor& out)
    {
        out = at;
        return std::fabs(end.second) <= 8.0f;
    };
    RoundConfig const config;
    std::vector<Threat> const drawn{ { 25.0f, -5.0f, 8.4f, 1 }, { 25.0f, 5.0f, 8.4f, 2 } };
    bool const round = Round(from, 0.0f, to, drawn, passage, config).Found;
    REQUIRE_FALSE(round);
    REQUIRE(LooksPastDrawn(round, drawn.size(), 0.0f, 60.0f));
    RoundWay const past = Round(from, 0.0f, to, {}, passage, config);
    REQUIRE(past.Found);
    REQUIRE(WalksPastDrawn(round, 0.0f, past.Found, past.Length));
    REQUIRE_FALSE(WalksPastDrawn(round, 0.0f, false, 0.0f));
    // A short way round them is taken, and without drawn creatures ahead there is nothing to leave out.
    REQUIRE_FALSE(LooksPastDrawn(true, drawn.size(), 75.0f, 62.0f));
    REQUIRE_FALSE(LooksPastDrawn(false, 0, 0.0f, 60.0f));
    // One that leads over the hill beside the passage is not, unless the way past them is as long.
    REQUIRE(LooksPastDrawn(true, drawn.size(), 96.0f, 61.0f));
    REQUIRE(WalksPastDrawn(true, 96.0f, true, 63.0f));
    REQUIRE_FALSE(WalksPastDrawn(true, 96.0f, true, 90.0f));
    REQUIRE_FALSE(WalksPastDrawn(true, 96.0f, false, 0.0f));
}

TEST_CASE("BotPullApproach: a puller that takes a loose creature back walks on to its leg's creature", "[bots][BotPullApproach]")
{
    REQUIRE(WalksToPlace(false));
    REQUIRE_FALSE(WalksToPlace(true));
}

TEST_CASE("BotPullApproach: the puller's pet stays with it until the gather stands", "[bots][BotPullApproach]")
{
    REQUIRE(PetStaysWithPuller(true, false, true));
    REQUIRE_FALSE(PetStaysWithPuller(true, true, true));
    REQUIRE_FALSE(PetStaysWithPuller(false, false, true));
    // Another member's pet fights beside its owner.
    REQUIRE_FALSE(PetStaysWithPuller(true, false, false));
}

TEST_CASE("BotPullApproach: a puller whose every way back wakes a pack stands where it is", "[bots][BotPullApproach]")
{
    REQUIRE(StandsShort(true, false, true));
    REQUIRE_FALSE(StandsShort(true, true, true));
    // A straight walk that wakes nobody is walked, as is one where no way is planned.
    REQUIRE_FALSE(StandsShort(true, false, false));
    REQUIRE_FALSE(StandsShort(false, false, true));

    // The Hoardmonger's gather at (4191.9, -5105.4) and its stand at (4244.9, -5205.8): the straight walk enters the Strikers' radius, as the
    // recorded one did; the way down the west side and along the south does not.
    std::vector<Threat> const strikers = { { 4216.6f, -5143.0f, 14.0f }, { 4214.2f, -5146.0f, 14.0f }, { 4218.8f, -5146.0f, 14.0f } };
    REQUIRE(FirstOnSegment({ 4191.9f, -5105.4f }, { 4244.9f, -5205.8f }, strikers) >= 0);
    REQUIRE(FirstOnWalk({ 4191.9f, -5105.4f }, { { 4191.0f, -5139.0f }, { 4202.0f, -5165.0f }, { 4244.9f, -5205.8f } }, strikers) == -1);
}

TEST_CASE("BotPullApproach: a wait point inside a lasting ground area", "[bots][BotPullApproach]")
{
    std::vector<Threat> const grounds = { { 10.0f, 0.0f, 4.0f }, { 30.0f, 0.0f, 4.0f } };
    REQUIRE(InGround({ 12.0f, 1.0f }, grounds));
    REQUIRE_FALSE(InGround({ 20.0f, 0.0f }, grounds));
    REQUIRE_FALSE(InGround({ 12.0f, 1.0f }, {}));
}

TEST_CASE("Pull approach: the members' wait point follows a walk that leads round to a far stand", "[BotPullApproach]")
{
    using BotPullApproach::WaitFollows;
    // The puller 149 yd from the stand, its walk comes no nearer: the point behind it counts.
    CHECK(WaitFollows(152.0f, 147.0f, 149.0f));
    // Away from the stand to a pack and back: the members do not follow.
    CHECK_FALSE(WaitFollows(170.0f, 147.0f, 180.0f));
    // Beside the stand only a nearer point counts, whichever of the two is near.
    CHECK_FALSE(WaitFollows(58.0f, 55.0f, 90.0f));
    CHECK_FALSE(WaitFollows(70.0f, 65.0f, 40.0f));
}

TEST_CASE("BotPullApproach: one pack brought to a fight is drawn as a gather", "[bots][pullapproach]")
{
    using BotPullApproach::BringsToFight;
    REQUIRE(BringsToFight(false, true, false, true));
    // A gather of more takes the pack along; without a living fight the puller opens on the pack where it stands.
    REQUIRE_FALSE(BringsToFight(true, true, false, true));
    REQUIRE_FALSE(BringsToFight(false, true, false, false));
    REQUIRE_FALSE(BringsToFight(false, false, false, true));
    // A boss is opened on, not drawn.
    REQUIRE_FALSE(BringsToFight(false, true, true, true));
}

TEST_CASE("BotPullApproach: a fight stays where it is while a chain adds one near pack", "[bots][pullapproach]")
{
    using BotPullApproach::BringsToFight;
    using BotPullApproach::FightStays;
    // Den of Nalorakk: ten creatures of the first pull alive, the next pack 35 yd on.
    REQUIRE(FightStays(10, true, 42.0f, false));
    REQUIRE(BringsToFight(true && !FightStays(10, true, 42.0f, false), true, false, true));
    // Few creatures left, packs of two route pulls, a far pack and a chain's own stand take the fight along.
    REQUIRE_FALSE(FightStays(BotPullApproach::STAYS_CREATURES - 1, true, 42.0f, false));
    REQUIRE_FALSE(FightStays(10, false, 42.0f, false));
    REQUIRE_FALSE(FightStays(10, true, BotPullApproach::STAYS_YD + 1.0f, false));
    REQUIRE_FALSE(FightStays(10, true, 42.0f, true));
}

TEST_CASE("BotPullApproach: a creature that walked off its pack is not followed from the last draw", "[bots][pullapproach]")
{
    using BotPullApproach::FollowsStraggler;
    // The Gatherer of the Spirit of Hunger's pack in Den of Nalorakk, 25 yd along its path when the pack was drawn.
    REQUIRE_FALSE(FollowsStraggler(true, true, true, 24.7f));
    REQUIRE(FollowsStraggler(true, true, true, 10.0f));
    REQUIRE(FollowsStraggler(true, true, false, 24.7f));
    REQUIRE(FollowsStraggler(true, false, true, 24.7f));
    // Brought to a stand of its own the fight does not move with it.
    REQUIRE(FollowsStraggler(false, true, true, 24.7f));
}

TEST_CASE("BotPullApproach::StandsIn refuses a stand beside a waiting pack", "[bots][pullapproach]")
{
    // Three Keen-Eyed Strikers in Den of Nalorakk behind a corner, and the stand 8 yd from the nearest.
    std::vector<Threat> const strikers = { { 4216.6f, -5141.2f, 16.5f, 1 }, { 4214.2f, -5145.7f, 16.5f, 2 }, { 4218.8f, -5145.4f, 16.5f, 3 } };
    REQUIRE(StandsIn({ 4209.7f, -5152.0f }, strikers));
    REQUIRE(StandsIn({ 4204.0f, -5152.0f }, strikers));
    REQUIRE_FALSE(StandsIn({ 4196.0f, -5156.0f }, strikers));
}

TEST_CASE("BotPullApproach::FirstOnWalk meets the pack a walk bends into beside a clear line", "[bots][pullapproach]")
{
    // The walk from a stand between two packs to the next pull: the line passes the Strikers, the pathfinder's walk does not.
    std::vector<Threat> const strikers = { { 4216.6f, -5141.2f, 18.5f, 1 } };
    Point const from{ 4260.0f, -5127.0f };
    Point const to{ 4195.0f, -5110.0f };
    REQUIRE(FirstOnWalk(from, { to }, strikers) == -1);
    REQUIRE(FirstOnWalk(from, { { 4226.0f, -5137.0f }, to }, strikers) == 0);
}

TEST_CASE("BotPullApproach::GatherGroup keeps a named route's pulls in their order", "[bots][pullapproach]")
{
    // The first gather after The Hoardmonger in Den of Nalorakk, from the boss's room: pull 12 stands 3 yd nearer than pull 10.
    Point const from{ 4254.0f, -5232.0f };
    auto const order = [&](bool named)
    {
        std::vector<Stop> const stops = {
            { 4260.6f, -5431.4f, GatherGroup(1, named, 12) }, { 4230.1f, -5435.5f, GatherGroup(1, named, 10) },
            { 4199.9f, -5462.6f, GatherGroup(1, named, 11) }, { 4240.0f, -5440.0f, GatherGroup(UINT32_MAX, named, 9) } };
        std::vector<uint32> firsts;
        for (std::vector<uint32> const& pack : GatherPacks(from, stops, 5.0f))
            firsts.push_back(pack.front());
        return firsts;
    };
    CHECK(order(true) == std::vector<uint32>{ 1, 2, 0, 3 });
    CHECK(order(false).front() == 0);
    CHECK(order(false).back() == 3);
}

TEST_CASE("BotPullApproach: the walk to a boss brought to a fight ends with the boss's fight", "[Bots]")
{
    using BotPullApproach::BossWalk;
    using BotPullApproach::BossWalkOf;
    using BotPullApproach::BossLimit;
    // The puller is in the fight it left all the way: that alone ends nothing.
    REQUIRE(BossWalkOf(false, false, false) == BossWalk::Goes);
    REQUIRE(BossWalkOf(false, false, true) == BossWalk::Limit);
    REQUIRE(BossWalkOf(false, true, false) == BossWalk::Met);
    // A boss that fights is opened, whatever else came along.
    REQUIRE(BossWalkOf(true, true, true) == BossWalk::Opened);
    REQUIRE_FALSE(BossLimit(false, BotPullApproach::STOP_PCT));
    REQUIRE(BossLimit(false, BotPullApproach::STOP_PCT - 1.0f));
    REQUIRE(BossLimit(true, 100.0f));
}

TEST_CASE("BotPullApproach: a gather is not fought where its last pack was drawn when a waiting creature stands beside that place", "[bots][pullapproach]")
{
    REQUIRE(LeavesDrawPlace(false, true, 10.0f));
    REQUIRE_FALSE(LeavesDrawPlace(true, true, 10.0f));
    // No clear place near: it is fought where the puller stands.
    REQUIRE_FALSE(LeavesDrawPlace(false, false, -1.0f));
    REQUIRE_FALSE(LeavesDrawPlace(false, true, 1.0f));

    // A place with a pack 16.8 yd away and a clear one 15 yd farther off: a walk back that ended a regroup's distance short of it would
    // stand a member's spread inside the pack's notice, the walk to a moved stand does not.
    constexpr float AGGRO = 16.5f, SPREAD = 8.0f;
    REQUIRE(16.8f - SPREAD < AGGRO);
    REQUIRE(16.8f + 15.0f - RegroupYd(false, 8.0f) - SPREAD < AGGRO);
    REQUIRE(16.8f + 15.0f - RegroupYd(true, 8.0f) - SPREAD > AGGRO);
}

TEST_CASE("BotPullApproach: a begun stand closes its pack while the puller is off the wait point", "[Bots]")
{
    using BotPullApproach::StandRunsAway;
    REQUIRE(StandRunsAway(true, false, 20));
    REQUIRE(StandRunsAway(true, false, BotPullApproach::SOONER_KEY_MAX));
    REQUIRE_FALSE(StandRunsAway(true, false, 24));  // the next pull waits until the puller is back
    REQUIRE_FALSE(StandRunsAway(false, false, 20)); // the puller still walks back to its stand
    REQUIRE_FALSE(StandRunsAway(true, true, 20));   // a carried pack closes at its stand or at the boss
    REQUIRE_FALSE(StandRunsAway(true, false, 0));   // no keystone run
}

TEST_CASE("BotPullApproach: the puller of a fetch turns back where its pull reaches the creature", "[Bots]")
{
    using BotPullApproach::FetchReachYd;
    REQUIRE(FetchReachYd(20, 30.0f) == 30.0f);
    REQUIRE(FetchReachYd(24, 30.0f) == 0.0f);   // the whole way is counted
    REQUIRE(FetchReachYd(0, 30.0f) == 0.0f);
    REQUIRE(FetchReachYd(20, 0.0f) == 0.0f);    // no pull from afar
}

TEST_CASE("BotPullApproach: the puller brings its gather to the place of a tank stand", "[Bots]")
{
    using namespace BotPullApproach;
    // The pack beside the place is drawn from the place, any other from afar.
    // A pack beyond the leg's own is drawn as it comes in reach; one that plants a creature waits until the puller stands before the planting.
    REQUIRE(DrawnAhead(false, 0.0f, 30.0f));
    REQUIRE_FALSE(DrawnAhead(true, 6.0f, 14.0f));
    REQUIRE(DrawnAhead(true, 6.0f, 5.0f));
    REQUIRE_FALSE(DrawnAhead(true, 0.0f, 5.0f));                // when it plants is not known
    REQUIRE(AwaitsPlace(true, true, 45.0f));
    REQUIRE_FALSE(AwaitsPlace(true, true, PLACE_DRAW_YD));
    REQUIRE_FALSE(AwaitsPlace(true, false, 45.0f));
    REQUIRE_FALSE(AwaitsPlace(false, true, 45.0f));
    // Its rotation leaves that pack alone as long.
    REQUIRE(StrikeAwaitsPlace(true, false, AwaitsPlace(true, true, 45.0f)));
    REQUIRE_FALSE(StrikeAwaitsPlace(true, false, AwaitsPlace(true, true, PLACE_DRAW_YD)));
    REQUIRE_FALSE(StrikeAwaitsPlace(true, true, AwaitsPlace(true, true, 45.0f)));   // it fights already
    REQUIRE_FALSE(StrikeAwaitsPlace(false, false, AwaitsPlace(true, true, 45.0f))); // no gather is drawn
    REQUIRE(GoesToPlace(true, false, 60.0f, 5.0f));
    REQUIRE_FALSE(GoesToPlace(true, false, 60.0f, -1.0f));      // a creature that waits notices the party there
    REQUIRE(GoesToPlace(true, true, PLACE_NEAR_YD, 5.0f));
    REQUIRE_FALSE(GoesToPlace(true, true, 60.0f, 5.0f));        // a draw it broke off is fought here
    REQUIRE_FALSE(GoesToPlace(false, false, 5.0f, 5.0f));
    REQUIRE(KeepsPlace(false, 90.0f));
    REQUIRE(KeepsPlace(true, 10.0f));
    REQUIRE_FALSE(KeepsPlace(true, 90.0f));                     // the first packs of a gather whose place lies behind the next ones
}

TEST_CASE("BotPullApproach: a caster that stands behind the walk to the stand is pulled along", "[bots][pull]")
{
    using BotPullApproach::PullsTrailing;
    CHECK(PullsTrailing(true, 28.0f));
    CHECK(PullsTrailing(true, BotPullApproach::TRAIL_PULL_YD));
    // Near the puller its kick answers the cast; one that runs after it catches up.
    CHECK_FALSE(PullsTrailing(true, 6.0f));
    CHECK_FALSE(PullsTrailing(false, 28.0f));
}

TEST_CASE("BotPullApproach: a pack fetched to the party is run into before it is drawn", "[bots][pull]")
{
    using namespace BotPullApproach;
    CHECK(FetchesPack(true, true, 1, 4));
    CHECK_FALSE(FetchesPack(true, true, 3, 4));     // a gather of several packs draws on its way
    CHECK_FALSE(FetchesPack(true, true, 1, 0));
    CHECK_FALSE(FetchesPack(true, false, 1, 4));    // fought where it stands
    CHECK_FALSE(FetchesPack(false, true, 1, 4));
    CHECK_FALSE(DrawsFrom(true, 43.0f));
    CHECK(DrawsFrom(true, 18.0f));
    CHECK(DrawsFrom(false, 43.0f));
}

TEST_CASE("BotPullApproach: the wait for creatures the logs leave alone outlasts the legs they close", "[bots][pull]")
{
    BotPullApproach::ClosedFor closes;
    CHECK(closes.Seen(1000) == 0);
    // A leg is given up after 10 s; the next one is closed by the same creatures.
    CHECK(closes.Seen(11000) == 10000);
    CHECK(closes.Seen(11100) == 10100);
    CHECK(closes.Seen(21000) == 20000);
    // A way that was open in between begins it again.
    CHECK(closes.Seen(21000 + BotPullApproach::ClosedFor::OPEN_MS + 1) == 0);
    closes = {};
    CHECK(closes.Seen(60000) == 0);
}

TEST_CASE("BotPullApproach: a pack is met where no patrol comes before the fight ends", "[bots][pull]")
{
    CHECK(MeetsClear(-1.0f));
    CHECK_FALSE(MeetsClear(0.0f));
    CHECK_FALSE(MeetsClear(28.0f));
}

TEST_CASE("BotPullApproach: the puller turns back to a pack that trails it", "[bots][pull]")
{
    Point const from{ 0.0f, 0.0f };
    Point const place{ 0.0f, -10.0f };
    // Five beside it, ten strung out 30 to 48 yd behind.
    std::vector<Comer> trailing(5, Comer{ { 2.0f, 2.0f }, 6.4f });
    for (int i = 0; i < 10; ++i)
        trailing.push_back({ { 0.0f, 30.0f + 2.0f * float(i) }, 6.4f });
    std::vector<MeetSpot> const spots = MeetSpots(from, place, 9.0f, trailing);
    REQUIRE_FALSE(spots.empty());
    MeetSpot const& best = spots.front();
    CHECK(best.At.second >= 12.0f);
    CHECK(best.At.second <= MEET_PLACE_YD + place.second);
    CHECK(best.WalkYd <= MEET_WALK_YD);
    CHECK(best.Sec + 2.0f < ClosesSec(place, trailing));
    for (MeetSpot const& spot : spots)
        CHECK(std::hypot(spot.At.first - place.first, spot.At.second - place.second) <= MEET_PLACE_YD);

    // A pack that runs beside it goes to the place with it.
    std::vector<Comer> const beside(12, Comer{ { 3.0f, 3.0f }, 8.0f });
    CHECK(MeetSpots(from, place, 9.0f, beside).empty());
    // Creatures that do not come are no reason to turn, and of a few of them the share does not wait.
    std::vector<Comer> standing = beside;
    standing.push_back({ { 0.0f, 50.0f }, 0.0f });
    CHECK(ClosesSec(place, standing) < 2.0f);
    CHECK(MeetSpots(from, place, 9.0f, std::vector<Comer>(5, Comer{ { 0.0f, 80.0f }, 0.0f })).empty());
}

TEST_CASE("BotPullApproach: the puller meets the pack where its party is beside it", "[bots][pull]")
{
    Point const from{ 0.0f, 0.0f };
    // The pack is at the puller, a damage dealer 50 yd behind and a healer beside it.
    std::vector<Comer> const pack(8, Comer{ { 2.0f, 2.0f }, 7.0f });
    std::vector<Comer> const members{ { { 0.0f, 50.0f }, 7.0f }, { { 5.0f, 5.0f }, 7.0f } };
    CHECK(PartyLateSec(from, 0.0f, members) > 3.5f);
    CHECK(MeetSpots(from, from, 8.0f, pack).empty());
    std::vector<MeetSpot> const spots = MeetSpots(from, from, 8.0f, pack, members);
    REQUIRE_FALSE(spots.empty());
    MeetSpot const& best = spots.front();
    CHECK(best.At.second >= 8.0f);
    CHECK(best.LateSec < 0.5f);
    // A party beside the puller is no reason to turn, and one far off counts no more than the bound.
    CHECK(MeetSpots(from, from, 8.0f, pack, { members[1] }).empty());
    CHECK(PartyLateSec(from, 0.0f, { { { 0.0f, 400.0f }, 7.0f } }) == MEET_PARTY_MAX_SEC);
    CHECK(PartyLateSec(from, 0.0f, {}) == 0.0f);
}

TEST_CASE("BotPullApproach: the caster of a grave cast is pulled in and walked to before another", "[bots][pull]")
{
    // The pull: the dearer caster before a farther one, the farther of two that cost alike.
    REQUIRE(PulledBefore({ 1.9f, 14.0f }, { 0.0f, 25.0f }));
    REQUIRE_FALSE(PulledBefore({ 0.0f, 25.0f }, { 1.9f, 14.0f }));
    REQUIRE(PulledBefore({ 0.3f, 25.0f }, { 0.5f, 14.0f }));
    REQUIRE(PulledBefore({ 1.7f, 25.0f }, { 1.9f, 14.0f }));

    // The walk: the grave caster first, then the nearer one.
    REQUIRE(WalkedToBefore({ 0.9f, 40.0f }, { 0.0f, 12.0f }));
    REQUIRE_FALSE(WalkedToBefore({ 0.0f, 12.0f }, { 0.9f, 40.0f }));
    REQUIRE(WalkedToBefore({ 0.0f, 12.0f }, { 0.3f, 20.0f }));

    REQUIRE(CasterWalkYd(0.5f, 25.0f) == 25.0f);
    REQUIRE(CasterWalkYd(0.8f, 25.0f) == FAR_CASTER_YD);
}

TEST_CASE("BotPullApproach: an interrupt brings in a caster that stands off the stand", "[bots][pull]")
{
    REQUIRE(BroughtIn(true, true, 45.0f));
    REQUIRE_FALSE(BroughtIn(true, true, 12.0f));
    REQUIRE_FALSE(BroughtIn(true, false, 45.0f));      // it walks in already
    REQUIRE_FALSE(BroughtIn(false, true, 45.0f));      // the party still draws, or carries the pack on
    REQUIRE_FALSE(BroughtIn(true, true, 60.0f));
}

TEST_CASE("BotPullApproach::Eased keeps a walk back the slack off a creature its draw stands beside", "[BotPullApproach]")
{
    // The walk begins 13 yd off a creature with an aggro range of 11 and a disk of 16: with the slack in its range it comes no nearer than that.
    std::vector<Threat> const threats{ { 13.0f, 0.0f, 16.0f, 1 } };
    Point const from{ 0.0f, 0.0f }, to{ 60.0f, 0.0f };
    float const slackYd = BotWayRules::REACH_SLACK_YD;
    REQUIRE(slackYd > 0.0f);
    float const bare = Eased(threats, { 11.0f }, from, to)[0].Radius;
    float const kept = Eased(threats, { 11.0f + slackYd }, from, to)[0].Radius;
    CHECK(bare == Catch::Approx(11.0f));
    CHECK(kept == Catch::Approx(std::min(11.0f + slackYd, 12.5f)));
    CHECK(kept > bare);
}

TEST_CASE("BotPullApproach::HoldsOnWalked", "[BotPullApproach]")
{
    // A stand at the pack without a clear place there: the pack comes to a place the tank walked.
    CHECK(HoldsOnWalked(false, true, false));
    // A clear place was found, the walked ones were tried already, or only a patrol comes by later.
    CHECK_FALSE(HoldsOnWalked(true, true, false));
    CHECK_FALSE(HoldsOnWalked(false, false, false));
    CHECK_FALSE(HoldsOnWalked(false, true, true));
}

TEST_CASE("BotPullApproach: a drawn pack is not led a long way round across a patrol's walk", "[bots][pullapproach]")
{
    using BotPullApproach::RoundPastPatrol;
    CHECK(RoundPastPatrol(true, 101.0f, 55.0f, -3.0f));
    // The patrol keeps off it, the way is about as long as the straight one, nobody follows the puller yet.
    CHECK_FALSE(RoundPastPatrol(true, 101.0f, 55.0f, 4.0f));
    CHECK_FALSE(RoundPastPatrol(true, 70.0f, 55.0f, -3.0f));
    CHECK_FALSE(RoundPastPatrol(false, 101.0f, 55.0f, -3.0f));
}

TEST_CASE("BotPullApproach: a lone creature on the way to the next pack is drawn beside it", "[bots][pullapproach]")
{
    using BotPullApproach::DrawsBeside;
    CHECK(DrawsBeside(true, 73.0f, 15.0f));
    CHECK_FALSE(DrawsBeside(false, 73.0f, 15.0f));      // a pack is drawn from range
    CHECK_FALSE(DrawsBeside(true, 20.0f, 15.0f));       // the next pack stands beside it
    CHECK_FALSE(DrawsBeside(true, 73.0f, 120.0f));      // the puller turns back for the next pack
}

TEST_CASE("PullApproach: the way round where a patrol will be", "[botpull]")
{
    using BotPullApproach::TakesTimedRound;
    CHECK(TakesTimedRound(3.0f, -4.0f, 110.0f, 100.0f));
    // It passes the patrol farther off, though not outside its reach.
    CHECK(TakesTimedRound(-1.0f, -6.0f, 110.0f, 100.0f));
    CHECK_FALSE(TakesTimedRound(-5.0f, -6.0f, 110.0f, 100.0f));
    CHECK_FALSE(TakesTimedRound(3.0f, -4.0f, 150.0f, 100.0f));
    CHECK_FALSE(TakesTimedRound(9.0f, 2.0f, 100.0f, 100.0f));
}

TEST_CASE("BotPullApproach: a gather is led round the whole walk of a patrol", "[bots][pull]")
{
    using BotPullApproach::KeepsOffWalk;
    CHECK(KeepsOffWalk(true, true, 88.0f, 72.0f));
    CHECK(KeepsOffWalk(true, true, 60.0f, 72.0f));
    CHECK_FALSE(KeepsOffWalk(false, true, 60.0f, 72.0f));       // the way is off the walk already
    CHECK_FALSE(KeepsOffWalk(true, false, 0.0f, 72.0f));        // the floor leaves no room beside it
    CHECK_FALSE(KeepsOffWalk(true, true, 72.0f + BotPullApproach::DRAWN_ROUND_YD + 1.0f, 72.0f));
}

TEST_CASE("BotPullApproach: the pack off the patrol's walk is drawn before the one behind it", "[bots][pull]")
{
    using BotPullApproach::OffWalkFirst;
    CHECK(OffWalkFirst(138.0f, 109.0f));
    CHECK_FALSE(OffWalkFirst(170.0f, 109.0f));      // it lies the other way
}

TEST_CASE("BotPullApproach: a creature that walked out of the taunt's reach is gone after or waited for", "[bots][pull]")
{
    using namespace BotPullApproach;
    CHECK(WalkedOff(35.0f, 30.0f));
    CHECK_FALSE(WalkedOff(29.0f, 30.0f));
    CHECK_FALSE(WalkedOff(35.0f, 0.0f));        // no taunt is ready: another rule walks on
    CHECK(AtDrawMs(false, 2500) == 2500);
    CHECK(AtDrawMs(true, 2500) == WALKED_OFF_MS);
    CHECK(AtDrawMs(true, WALKED_OFF_MS + 2000) == WALKED_OFF_MS + 2000);
}

TEST_CASE("BotPullApproach: a gather whose time ran out on the walk to its first creature is decided again", "[bots][pull]")
{
    CHECK(BotPullApproach::WalksAgain(true, false, 1));
    CHECK(BotPullApproach::WalksAgain(true, false, 2));
    // Its packs are pulled one by one after that, and a gather that drew a creature fights what it has.
    CHECK_FALSE(BotPullApproach::WalksAgain(true, false, BotPullApproach::WALKS_MAX));
    CHECK_FALSE(BotPullApproach::WalksAgain(true, true, 1));
    CHECK_FALSE(BotPullApproach::WalksAgain(false, false, 1));
}

TEST_CASE("BotPullApproach: the way to a fetched pack ends where the puller draws it from", "[bots][pull]")
{
    using BotPullApproach::DrawEndYd;
    using BotPullApproach::DrawsFrom;
    CHECK(DrawsFrom(true, DrawEndYd(true, 28.0f)));
    CHECK_FALSE(DrawsFrom(true, 28.0f));
    CHECK(DrawEndYd(true, 8.0f) == 8.0f);
    CHECK(DrawEndYd(true, 0.0f) == 0.0f);
    CHECK(DrawEndYd(false, 28.0f) == 28.0f);
}

TEST_CASE("BotPullApproach: a waiting pack that shuts the only way of a gather is not waited for", "[bots][pullapproach]")
{
    REQUIRE(BotPullApproach::ShutByCarry(true, false, false, false));
    // The drawn pack fights, another leg can be walked first, or this gather draws the waiting pack itself.
    REQUIRE_FALSE(BotPullApproach::ShutByCarry(true, true, false, false));
    REQUIRE_FALSE(BotPullApproach::ShutByCarry(true, false, true, false));
    REQUIRE_FALSE(BotPullApproach::ShutByCarry(true, false, false, true));
    // A single pull is deferred behind the carry instead.
    REQUIRE_FALSE(BotPullApproach::ShutByCarry(false, false, false, false));
}
