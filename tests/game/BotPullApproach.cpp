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

TEST_CASE("Pull approach: a way back from an errand goes round a pack beside it", "[BotPullApproach]")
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

TEST_CASE("Pull approach: the walk back to the stand ends at a ground area on it", "[BotPullApproach]")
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

TEST_CASE("Pull approach: the packs of a gather go in the order of the shortest walk to the stand", "[BotPullApproach]")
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
    // A patrol at a gather begun past the limit: it ends the draw only when it makes the fight clearly worse than the one the party took.
    REQUIRE_FALSE(StopsForJoined(2, 6, 0.11, 0.46, 0.25, true, true, 0.46));
    REQUIRE_FALSE(StopsForJoined(2, 8, 0.18, 0.58, 0.25, true, true, 0.51));
    REQUIRE(StopsForJoined(1, 4, 0.19, 1.0, 0.25, true, true, 0.41));
    REQUIRE(StopsForJoined(2, 6, 0.11, 0.46, 0.25, true, true, 0.10));
    // Nothing of the gather is drawn yet.
    REQUIRE(StopsForJoined(2, 6, 0.30, 0.10, 0.25, true, false, 0.46));
}

TEST_CASE("BotPullApproach: a pull that is its whole chain is brought to the place marked for the party", "[bots][BotPullApproach]")
{
    REQUIRE(BringsToPlace(true, 5, false, 185.0f, 20.0f));
    // It stands at the place, fights already, is dead, or its chain has no place for the party.
    REQUIRE_FALSE(BringsToPlace(true, 5, false, 15.0f, 20.0f));
    REQUIRE_FALSE(BringsToPlace(true, 5, true, 185.0f, 20.0f));
    REQUIRE_FALSE(BringsToPlace(true, 0, false, 185.0f, 20.0f));
    REQUIRE_FALSE(BringsToPlace(false, 5, false, 185.0f, 20.0f));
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

TEST_CASE("BotPullApproach::KeepsDraw leaves the global cooldown to the strike at the next pack", "[BotPullApproach]")
{
    REQUIRE(KeepsDraw(0.0f, 0.0f, 100.0f));
    REQUIRE(KeepsDraw(0.8f, 0.5f, 70.0f));
    REQUIRE_FALSE(KeepsDraw(1.5f, 0.0f, 100.0f));       // another cast's cooldown is over before the pack is in range
    REQUIRE_FALSE(KeepsDraw(0.0f, 4.0f, 100.0f));       // the strike cools down itself
    REQUIRE_FALSE(KeepsDraw(0.0f, 0.0f, 40.0f));
}

TEST_CASE("BotPullApproach::WalksToDraw keeps the dash off the last yards to the draw", "[BotPullApproach]")
{
    REQUIRE(WalksToDraw(0.5f));
    REQUIRE(WalksToDraw(DRAW_NEAR_YD));
    REQUIRE_FALSE(WalksToDraw(0.0f));       // in range: a draw that is not cast from here does not hold the dash
    REQUIRE_FALSE(WalksToDraw(DRAW_NEAR_YD + 5.0f));
}

TEST_CASE("The walk to a boss brought to a fight ends once a summoner of that fight has summoned again", "[BotPullApproach]")
{
    using BotPullApproach::BossWalk;
    using BotPullApproach::BossWalkOf;
    CHECK(BossWalkOf(false, false, false, false) == BossWalk::Goes);
    CHECK(BossWalkOf(false, false, false, true) == BossWalk::Summoned);
    CHECK(BossWalkOf(false, false, true, true) == BossWalk::Limit);
    CHECK(BossWalkOf(false, true, false, true) == BossWalk::Met);
    // A boss that fights the party is fought.
    CHECK(BossWalkOf(true, false, false, true) == BossWalk::Opened);
}

TEST_CASE("BotPullApproach::StandRunsAway ends a carried pack's stand once it has had its time", "[BotPullApproach]")
{
    CHECK_FALSE(StandRunsAway(false, false, true, 22));
    CHECK_FALSE(StandRunsAway(true, false, true, 22));
    CHECK(StandRunsAway(true, true, true, 22));
    // Another gather's stand goes on without its puller up to a key level.
    CHECK(StandRunsAway(true, false, false, 21));
    CHECK_FALSE(StandRunsAway(true, true, false, 22));
}
