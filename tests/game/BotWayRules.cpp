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
#include "BotWayRules.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace
{
    using namespace BotWayRules;

    auto const Always = [](Body const&, BotPatrolRules::TrackPoint const&, Step const&) { return true; };

    Body Standing(uint64 id, float x, float y, float radius)
    {
        return { id, radius, { { x, y, 0.0f, 0.0f } } };
    }

    /// The Spirit of Hunger 245855, spawn 11000518, of the second gather in Den of Nalorakk, and the way from the first gate's spawn.
    Body const Spirit = Standing(11000518, 4253.9f, -5072.6f, 10.5f);
}

TEST_CASE("Way: a walk meets the creature it comes near and no other", "[botway]")
{
    std::vector<Step> const way{ { 4281.0f, -5084.0f, 0.0f }, { 4219.0f, -5063.0f, 0.0f } };
    std::vector<Body> const bodies{ Standing(1, 4270.0f, -5120.0f, 10.5f), Spirit };
    Meeting const meeting = FirstMeeting(way, 7.0f, bodies, Always);
    REQUIRE(meeting.Body == 1);
    CHECK(std::hypot(meeting.Member.X - 4253.9f, meeting.Member.Y + 5072.6f) < 10.5f);
    // The tank's way, 13 yd off it.
    CHECK(FirstMeeting({ { 4280.0f, -5060.0f, 0.0f }, { 4240.0f, -5059.0f, 0.0f } }, 7.0f, bodies, Always).Body < 0);
    // On another floor, or out of its sight.
    CHECK(FirstMeeting({ { 4281.0f, -5084.0f, 20.0f }, { 4219.0f, -5063.0f, 20.0f } }, 7.0f, bodies, Always).Body < 0);
    CHECK(FirstMeeting(way, 7.0f, bodies, [](auto const&, auto const&, auto const&) { return false; }).Body < 0);
}

TEST_CASE("Way: a creature far along the walk does not count yet", "[botway]")
{
    std::vector<Body> const bodies{ Standing(1, 95.0f, 0.0f, 11.7f) };
    CHECK(FirstMeeting({ { 0.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f } }, 7.0f, bodies, Always).Body < 0);
    CHECK(FirstMeeting({ { 60.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f } }, 7.0f, bodies, Always).Body == 0);
}

TEST_CASE("Way: a member within the radius already may leave and not come nearer", "[botway]")
{
    std::vector<Body> const bodies{ Standing(1, 0.0f, 0.0f, 10.0f) };
    CHECK(FirstMeeting({ { 8.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f } }, 7.0f, bodies, Always).Body < 0);
    CHECK(FirstMeeting({ { 8.0f, 0.0f, 0.0f }, { -30.0f, 0.0f, 0.0f } }, 7.0f, bodies, Always).Body == 0);
    // The way round starts from where it stands.
    std::vector<Step> const through{ { 8.0f, 0.0f, 0.0f }, { -30.0f, 0.0f, 0.0f } };
    auto const points = RoundPoints(through, { { 0.0f, 0.0f, 10.0f, 1 } }, {}, 2.0f);
    REQUIRE(!points.empty());
    CHECK(std::hypot(points[0].first, points[0].second) > 7.0f);
}

TEST_CASE("Way: a patrol counts where it is when the member comes there", "[botway]")
{
    // It walks across the way 28 yd ahead: at 7 yd a second the member is there in 4 seconds.
    std::vector<Step> const way{ { 0.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f } };
    Body const meets{ 1, 10.0f, { { 28.0f, 20.0f, 0.0f, 0.0f }, { 28.0f, -20.0f, 8.0f, 0.0f } } };
    CHECK(FirstMeeting(way, 7.0f, { meets }, Always).Body == 0);
    // By then this one is past, though it stands on the way now.
    Body const gone{ 2, 10.0f, { { 28.0f, 0.0f, 0.0f, 0.0f }, { 28.0f, -40.0f, 4.0f, 0.0f } } };
    CHECK(FirstMeeting(way, 7.0f, { gone }, Always).Body < 0);
    // And this one is not here yet, though it stands far off now.
    Body const comes{ 3, 10.0f, { { 40.0f, 60.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 6.0f, 0.0f } } };
    CHECK(FirstMeeting(way, 7.0f, { comes }, Always).Body == 0);
}

TEST_CASE("Way: the points round lead past the creature on a clear side", "[botway]")
{
    std::vector<Step> const way{ { 4281.0f, -5084.0f, 0.0f }, { 4219.0f, -5063.0f, 0.0f } };
    std::vector<BotPullApproach::Threat> const met{ { 4253.9f, -5072.6f, 10.5f, 11000518 } };
    auto const both = RoundPoints(way, met, {}, 2.0f);
    REQUIRE(both.size() == 2);
    for (auto const& p : both)
        CHECK(std::hypot(p.first - 4253.9f, p.second + 5072.6f) > 10.5f);
    // Another pack on the south side leaves the north one.
    auto const one = RoundPoints(way, met, { { 4252.0f, -5092.0f, 10.5f, 2 } }, 2.0f);
    REQUIRE(one.size() == 1);
    CHECK(one[0].second > -5076.0f);
    // No way round when the walk ends beside it, or both sides are taken.
    CHECK(RoundPoints({ way[0], { 4256.0f, -5074.0f, 0.0f } }, met, {}, 2.0f).empty());
    CHECK(RoundPoints(way, met, { { 4252.0f, -5092.0f, 10.5f, 2 }, { 4256.0f, -5053.0f, 10.5f, 3 } }, 2.0f).empty());
}

TEST_CASE("Way: creatures that stand together are gone round as one", "[botway]")
{
    auto const joined = BotPullApproach::Joined({ { 0.0f, 0.0f, 10.0f, 1 }, { 8.0f, 0.0f, 10.0f, 2 }, { 60.0f, 0.0f, 10.0f, 3 } });
    REQUIRE(joined.size() == 2);
    CHECK(joined[0].X == Catch::Approx(4.0f));
    CHECK(joined[0].Radius == Catch::Approx(14.0f));
    auto const points = RoundPoints({ { -40.0f, 1.0f, 0.0f }, { 45.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 10.0f, 1 }, { 8.0f, 0.0f, 10.0f, 2 } }, {}, 2.0f);
    REQUIRE(!points.empty());
    CHECK(std::hypot(points[0].first - 4.0f, points[0].second) > 14.0f);
}

TEST_CASE("Way: a place to stand is free of a patrol that walks on into it", "[botway]")
{
    // A patrol 14 yd away comes at 2.5 yd/s; its radius is 11.5 yd.
    Body const patrol{ 11000565, 11.5f, { { 14.0f, 0.0f, 0.0f, 0.0f }, { -16.0f, 0.0f, 12.0f, 0.0f } } };
    CHECK(PatrolReaches({ patrol }, { 0.0f, 0.0f, 0.0f }, 8.0f));
    CHECK_FALSE(PatrolReaches({ patrol }, { 0.0f, 0.0f, 0.0f }, 0.5f));
    CHECK_FALSE(PatrolReaches({ patrol }, { 0.0f, 12.0f, 0.0f }, 8.0f));
    CHECK_FALSE(PatrolReaches({ patrol }, { 0.0f, 0.0f, 20.0f }, 8.0f));
    // A creature that stands is the walk's matter.
    CHECK_FALSE(PatrolReaches({ Standing(1, 4.0f, 0.0f, 10.0f) }, { 0.0f, 0.0f, 0.0f }, 8.0f));
}

TEST_CASE("Way: a member with every way on closed goes back to the tank's walk, the newest point first", "[botway]")
{
    std::vector<std::array<float, 3>> walked;
    for (float x = 0.0f; x <= 300.0f; x += 3.0f)
        walked.push_back({ x, 0.0f, 0.0f });
    std::vector<std::size_t> const picks = WalkedPicks(walked, { 60.0f, 50.0f, 0.0f }, 0);
    REQUIRE(picks.size() == WALKED_TRIES);
    // Within 80 yd: no farther than x = 122, and apart from one another.
    CHECK(walked[picks.front()][0] == 120.0f);
    for (std::size_t i = 1; i < picks.size(); ++i)
        CHECK(walked[picks[i - 1]][0] - walked[picks[i]][0] >= WALKED_APART_YD);
    // Once on it the member only goes up it.
    CHECK(WalkedPicks(walked, { 60.0f, 50.0f, 0.0f }, 39).size() == 1);
    CHECK(WalkedPicks(walked, { 60.0f, 50.0f, 0.0f }, 41).empty());
    // The whole way is looked at then, not its first 40 yd.
    std::vector<Body> const bodies{ Standing(1, 95.0f, 0.0f, 11.7f) };
    std::vector<Step> const way{ { 0.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f } };
    CHECK(FirstMeeting(way, 7.0f, bodies, Always).Body < 0);
    CHECK(FirstMeeting(way, 7.0f, bodies, Always, 0.0f, WALKED_LOOK_YD).Body == 0);
}

TEST_CASE("Way: a way round never leads back to where the member set out from", "[botway]")
{
    // Between two creatures the better side changes with a few yards: the second point is the first start.
    std::vector<BotPullApproach::Point> left;
    CHECK_FALSE(LeadsBack(left, { 4243.8f, -5090.0f }));
    left.emplace_back(4238.0f, -5084.0f);
    CHECK_FALSE(LeadsBack(left, { 4243.8f, -5090.0f }));
    left.emplace_back(4243.0f, -5090.0f);
    CHECK(LeadsBack(left, { 4236.4f, -5082.7f }));
    CHECK_FALSE(LeadsBack(left, { 4253.0f, -5096.0f }));
}

TEST_CASE("Way: a member that stepped back before a patrol waits until it has passed", "[botway]")
{
    // The patrol walks up to the point in front of the member and past it.
    Body const patrol{ 11000565, 11.5f, { { 24.0f, 0.0f, 0.0f, 0.0f }, { -16.0f, 0.0f, 16.0f, 0.0f } } };
    Step const point{ 0.0f, 8.0f, 0.0f };
    CHECK(GoesOn(false, 0, { patrol }, point));
    CHECK_FALSE(GoesOn(true, 200, { patrol }, point));
    CHECK(GoesOn(true, BACK_MS, { patrol }, point));
    CHECK(GoesOn(true, 200, { patrol }, { 0.0f, 20.0f, 0.0f }));
}

TEST_CASE("Way: the search over the floor leads out of a pocket the puller's search does not", "[botway]")
{
    using namespace BotPullApproach;
    // Packs close three sides of the member's place; the goal lies behind them, and the way back out leads far round.
    std::vector<Threat> threats;
    for (float y = -36.0f; y <= 36.0f; y += 12.0f)
        threats.push_back({ 25.0f, y, 12.0f, uint64(threats.size() + 1) });
    for (float x = -24.0f; x <= 12.0f; x += 12.0f)
        for (float const y : { -36.0f, 36.0f })
            threats.push_back({ x, y, 12.0f, uint64(threats.size() + 1) });
    FloorStep const flat = [](Point, Floor const&, Point, Floor& end) { end.Z = 0.0f; return true; };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 55.0f, 0.0f };
    REQUIRE_FALSE(Round(from, 0.0f, to, threats, flat).Found);
    RoundWay const way = Round(from, 0.0f, to, threats, flat, BotWayRules::FloorSearch());
    REQUIRE(way.Found);
    std::vector<Point> walk;
    for (WalkPoint const& point : way.Waypoints)
        walk.emplace_back(point.X, point.Y);
    walk.push_back(to);
    REQUIRE(FirstOnWalk(from, walk, threats) == -1);
}

TEST_CASE("Way: a member stands longer before a patrol and in a closed pocket than before a creature it can only pass", "[botway]")
{
    using namespace BotWayRules;
    // A patrol 10 yd on whose radius the member's way enters, walking off at 2.5 yd/s, is past before the member gives up.
    CHECK(HoldMaxMs(true, false) == HOLD_PATROL_MS);
    CHECK(HoldMaxMs(true, true) == HOLD_PATROL_MS);
    CHECK(HoldMaxMs(false, true) == HOLD_POCKET_MS);
    CHECK(HoldMaxMs(false, false) == HOLD_MAX_MS);
    Body patrol;
    patrol.Radius = 19.5f;
    for (float sec = 0.0f; sec <= 30.0f; sec += 1.0f)
        patrol.Places.push_back({ 0.0f, 21.0f + 2.5f * sec, sec, 0.0f });
    std::vector<Step> const way{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 45.0f, 0.0f } };
    auto const all = [](Body const&, BotPatrolRules::TrackPoint const&, Step const&) { return true; };
    CHECK(FirstMeeting(way, 7.0f, { patrol }, all).Body == 0);
    Body later = patrol;
    for (BotPatrolRules::TrackPoint& at : later.Places)
        at.Y += 2.5f * float(HOLD_PATROL_MS) / 1000.0f;
    CHECK(FirstMeeting(way, 7.0f, { later }, all).Body == -1);
    // The stay fits in the time the lane may lead a member.
    CHECK(HOLD_POCKET_MS < WALKED_MAX_MS);
    CHECK(HOLD_PATROL_MS < WALKED_MAX_MS);
}

TEST_CASE("Way: a member shut off from its tank is stranded after a while, whichever walk finds no way", "[botway]")
{
    using namespace BotWayRules;
    ShutClock clock;
    // Reborn at the entrance: the lane's pocket first, then the follow's walk round, both on one clock.
    constexpr uint32 START = 1000;
    constexpr uint32 STEP = ShutClock::GAP_MS - 500;
    uint32 now = START;
    for (; now < START + ShutClock::STRANDED_MS; now += STEP)
        CHECK_FALSE(clock.Note(now, now < START + 2 * STEP ? 0.0f : 3.0f, 0.0f));
    CHECK(clock.Note(now, 3.0f, 0.0f));
    CHECK(clock.SinceMs == START);
    // A way was found in between, or the member walked on: a new wait.
    now += ShutClock::GAP_MS + 1;
    CHECK_FALSE(clock.Note(now, 3.0f, 0.0f));
    CHECK(clock.SinceMs == now);
    now += STEP;
    CHECK_FALSE(clock.Note(now, 40.0f, 0.0f));
    CHECK(clock.SinceMs == now);
    CHECK(ShutClock::STRANDED_MS <= HOLD_POCKET_MS);
}

TEST_CASE("Way: the search over the floor tests its long legs in parts", "[botway]")
{
    using namespace BotPullApproach;
    uint32 asked = 0;
    // An open way of 900 yards with a corner in it.
    FloorStep const bent = [&asked](Point, Floor const&, Point to, Floor& end)
    {
        ++asked;
        end.Z = 0.0f;
        return std::fabs(to.second) < 6.0f || to.first > 880.0f;
    };
    Point const from{ 0.0f, 0.0f };
    Point const to{ 890.0f, 60.0f };
    RoundConfig unlimited = BotWayRules::FloorSearch();
    unlimited.MaxLegCells = 0;
    RoundWay const whole = Round(from, 0.0f, to, {}, bent, unlimited);
    uint32 const wholeAsked = asked;
    asked = 0;
    RoundWay const parts = Round(from, 0.0f, to, {}, bent, BotWayRules::FloorSearch());
    REQUIRE(whole.Found);
    REQUIRE(parts.Found);
    REQUIRE(asked < wholeAsked / 2);
    REQUIRE(parts.Length == Catch::Approx(whole.Length).margin(3.0f));
    Point last = from;
    for (WalkPoint const& point : parts.Waypoints)
    {
        REQUIRE(std::hypot(point.X - last.first, point.Y - last.second) <= 90.0f * 3.0f * 1.4143f + 0.1f);
        last = { point.X, point.Y };
    }
}

TEST_CASE("Way: a member that stepped back from a patrol waits while the patrol still comes to its goal", "[botway]")
{
    // The patrol walks along the x axis at 2.5 yd a second; the member stands beside its way, its goal lies on it.
    Body const patrol{ 1, 19.5f, { { -30.0f, 0.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 24.0f, 0.0f } } };
    Step const goal{ 0.0f, 5.0f, 0.0f }, here{ 0.0f, 21.0f, 0.0f };
    // The walk to the goal ends before the patrol is there: no meeting on it.
    REQUIRE(FirstMeeting({ here, { 0.0f, 19.0f, 0.0f } }, 7.0f, { patrol }, Always).Body < 0);
    CHECK(WaitsForPatrol(true, 500, { patrol }, here, goal));
    CHECK_FALSE(WaitsForPatrol(false, 500, { patrol }, here, goal));
    CHECK_FALSE(WaitsForPatrol(true, BACK_MS, { patrol }, here, goal));
    // Where it stands is no better: it is led on.
    CHECK_FALSE(WaitsForPatrol(true, 500, { patrol }, { 0.0f, 15.0f, 0.0f }, goal));
    CHECK_FALSE(WaitsForPatrol(true, 500, { patrol }, here, { 0.0f, 40.0f, 0.0f }));
}

TEST_CASE("Way: the puller is led on the walks no plan of its own keeps clear", "[botway]")
{
    CHECK(LeadsPuller({ .Chases = true }));
    CHECK(LeadsPuller({ .ToGate = true }));
    CHECK(LeadsPuller({ .Rests = true }));
    CHECK_FALSE(LeadsPuller({ .Planned = true, .Rests = true }));
    CHECK_FALSE(LeadsPuller({}));
    CHECK_FALSE(LeadsPuller({ .Planned = true, .Chases = true }));
    CHECK_FALSE(LeadsPuller({ .Attacked = true, .Chases = true }));
    CHECK_FALSE(LeadsPuller({ .Attacked = true, .Rests = true }));
    CHECK(LeadsPuller({ .Attacked = true, .ToGate = true }));
    CHECK_FALSE(LeadsPuller({ .Planned = true, .Attacked = true, .ToGate = true }));
    // Back to the fallen member with the pull's plan still open.
    CHECK(LeadsPuller({ .Planned = true, .Recovers = true }));
    CHECK_FALSE(LeadsPuller({ .Planned = true, .Attacked = true, .Recovers = true }));
    // It waits on the way of its gather with the pack on it.
    CHECK(LeadsPuller({ .Planned = true, .Attacked = true, .Waits = true }));
}

TEST_CASE("Way: the chase past a creature beside the pull meets it and has a way round", "[botway]")
{
    // The chase runs by a creature that stands 6 yd beside its line and notices the puller from 15 yd.
    std::vector<Step> const way{ { 4203.0f, -5178.3f, 0.0f }, { 4223.9f, -5167.3f, 0.0f }, { 4265.2f, -5154.0f, 0.0f } };
    std::vector<Body> const bodies{ Standing(1, 4248.9f, -5165.7f, 15.0f) };
    Meeting const meeting = FirstMeeting(way, 8.4f, bodies, Always);
    REQUIRE(meeting.Body == 0);
    CHECK_FALSE(RoundPoints(way, { { 4248.9f, -5165.7f, 15.0f, 1 } }, {}, 2.0f).empty());
}

TEST_CASE("Way: a boss the instance lets go soon counts where a place to wait is chosen", "[botway]")
{
    CHECK(WakesSoon(true, true, 12000, WAKES_SOON_MS));
    CHECK_FALSE(WakesSoon(true, true, 12000, LEAVES_BEFORE_MS));
    CHECK(WakesSoon(true, true, 4000, LEAVES_BEFORE_MS));
    // Another fight comes first, the moment is not known, or it is no encounter's boss.
    CHECK_FALSE(WakesSoon(true, true, 60000, WAKES_SOON_MS));
    CHECK_FALSE(WakesSoon(true, true, 0, WAKES_SOON_MS));
    CHECK_FALSE(WakesSoon(false, true, 12000, WAKES_SOON_MS));
}

TEST_CASE("Way: a member in reach of a creature that waits leaves it by the shortest way", "[botway]")
{
    // Nalorakk and the places members stood at while the tank drew the last gather.
    std::vector<Body> const bodies{ Standing(11000646, 5012.4f, -4857.3f, 18.5f) };
    for (Step const& here : { Step{ 5002.6f, -4848.0f, 0.0f }, Step{ 5008.3f, -4845.0f, 0.0f }, Step{ 4997.9f, -4846.4f, 0.0f } })
    {
        REQUIRE(InReachOf(bodies, here, Always) == 0);
        std::vector<Step> const out = WaysOut(bodies, here);
        REQUIRE(!out.empty());
        float const from = std::hypot(here.X - 5012.4f, here.Y + 4857.3f);
        CHECK(std::hypot(out[0].X - here.X, out[0].Y - here.Y) <= 18.5f - from + OUT_SLACK_YD + 2.0f * STEP_YD);
        CHECK(InReachOf(bodies, out[0], Always) < 0);
        // No step of it comes nearer.
        CHECK(FirstMeeting({ here, out[0] }, 7.0f, bodies, Always).Body < 0);
    }
    CHECK(InReachOf(bodies, { 4985.0f, -4850.0f, 0.0f }, Always) < 0);
    CHECK(InReachOf(bodies, { 5002.6f, -4848.0f, 30.0f }, Always) < 0);
    CHECK(InReachOf(bodies, { 5002.6f, -4848.0f, 0.0f }, [](auto const&, auto const&, auto const&) { return false; }) < 0);
}

TEST_CASE("Way: the way out of one reach does not lead through another", "[botway]")
{
    std::vector<Body> const bodies{ Standing(1, 0.0f, 0.0f, 12.0f), Standing(2, 24.0f, 0.0f, 12.0f) };
    std::vector<Step> const out = WaysOut(bodies, { 9.0f, 0.0f, 0.0f });
    REQUIRE(!out.empty());
    CHECK(std::fabs(out[0].Y) > 4.0f);
    for (Step const& end : out)
    {
        CHECK(InReachOf(bodies, end, Always) < 0);
        CHECK(FirstMeeting({ { 9.0f, 0.0f, 0.0f }, end }, 7.0f, bodies, Always).Body < 0);
    }
    // A patrol is stepped back from, not left.
    CHECK(InReachOf({ { 3, 12.0f, { { 0.0f, 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 4.0f, 0.0f } } } }, { 3.0f, 0.0f, 0.0f }, Always) < 0);
}

TEST_CASE("Way: who leaves the reach of a creature that waits", "[botway]")
{
    CHECK(LeavesReach(true, false, false, true, false));
    CHECK(LeavesReach(true, false, false, false, true));
    CHECK_FALSE(LeavesReach(true, false, false, false, false));     // its walk leads out already
    CHECK_FALSE(LeavesReach(true, true, false, true, false));
    CHECK_FALSE(LeavesReach(true, false, true, true, false));
    CHECK_FALSE(LeavesReach(false, false, false, true, false));
}

TEST_CASE("Way: a member behind the puller passes a creature where the puller passed it", "[botway]")
{
    // reach 16.5 with margins of 5: the puller passed at 19
    CHECK(PassedRadius(21.5f, 16.5f, 19.0f) == Catch::Approx(18.5f));
    // never inside the creature's own reach, never wider than the lane's radius
    CHECK(PassedRadius(21.5f, 16.5f, 10.0f) == Catch::Approx(17.0f));
    CHECK(PassedRadius(21.5f, 16.5f, 60.0f) == Catch::Approx(21.5f));
}

TEST_CASE("Way: a member behind the puller keeps the wider berth round a creature on no pull", "[botway]")
{
    // reach 16.5, margin 2, berth 3 more: the puller's own line at 19 is not the member's
    CHECK(FollowedRadius(21.5f, 3.0f, 2.0f, 19.0f, false) == Catch::Approx(21.5f));
    // with no way round it goes where the puller went, never inside the reach
    CHECK(FollowedRadius(21.5f, 3.0f, 2.0f, 19.0f, true) == Catch::Approx(18.5f));
    CHECK(FollowedRadius(21.5f, 3.0f, 2.0f, 10.0f, true) == Catch::Approx(17.0f));
    CHECK(FollowedRadius(21.5f, 3.0f, 2.0f, 60.0f, true) == Catch::Approx(18.5f));
}

TEST_CASE("Way: a member with no way round a creature on no pull passes it at the margin round any other", "[botway]")
{
    constexpr float AGGRO = 16.5f, EXTRA = 3.0f;
    Body unplanned = Standing(1, 0.0f, 0.0f, AGGRO + MARGIN_YD + EXTRA);
    unplanned.Unplanned = true;
    Body const planned = Standing(2, 200.0f, 0.0f, AGGRO + MARGIN_YD);
    std::vector<Body> const wide{ unplanned, planned };
    std::vector<Body> const narrow = Narrowed(wide, EXTRA);
    // The tank's walk 20 yd off it is shut at the wider berth alone.
    std::vector<Step> const way{ { -30.0f, 20.0f, 0.0f }, { 30.0f, 20.0f, 0.0f } };
    CHECK(FirstMeeting(way, 7.0f, wide, Always).Body == 0);
    CHECK(FirstMeeting(way, 7.0f, narrow, Always).Body < 0);
    // Its aggro radius and the margin stay shut, and no other creature's reach changes.
    CHECK(FirstMeeting({ { -30.0f, 18.0f, 0.0f }, { 30.0f, 18.0f, 0.0f } }, 7.0f, narrow, Always).Body == 0);
    CHECK(narrow[0].Radius >= AGGRO + MARGIN_YD);
    CHECK(narrow[1].Radius == planned.Radius);
}

TEST_CASE("Way: the puller's charge minds a creature it does not pull", "[botway]")
{
    CHECK(MindsLeap(true, false));
    CHECK_FALSE(MindsLeap(true, true));
    // Another member opens nothing: it minds the pull's own creatures too.
    CHECK(MindsLeap(false, true));
    CHECK(MindsLeap(false, false));
    // It lands 8 yd from a patrol that stands at the end of its walk.
    CHECK(FirstMeeting({ { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f } }, 21.0f, { Standing(1, 28.0f, 0.0f, 16.5f) }, Always).Body == 0);
}

TEST_CASE("Way: the tank's walk between two of its points, either way", "[botway]")
{
    std::vector<std::array<float, 3>> const walked{ { 0.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }, { 10.0f, 10.0f, 0.0f }, { 20.0f, 10.0f, 0.0f } };
    CHECK(WalkedBetween(walked, 0, { 21.0f, 11.0f, 0.0f }) == std::vector<std::size_t>{ 1, 2, 3 });
    CHECK(WalkedBetween(walked, 3, { 9.0f, 1.0f, 0.0f }) == std::vector<std::size_t>{ 2, 1 });
    CHECK(WalkedBetween(walked, 1, { 9.0f, 1.0f, 0.0f }).empty());
    CHECK(WalkedBetween(walked, 9, { 0.0f, 0.0f, 0.0f }).empty());
}

TEST_CASE("Way: a way over the floor out of a pocket is not undone by the point round it came from", "[botway]")
{
    // A puller south-west of a creature it keeps 43 yd from, inside those yards, on its way to the far side; walls shut the
    // east side and all but a way far round on the west side.
    BotPullApproach::Point const creature{ 4255.0f, -5073.0f }, goal{ 4330.0f, -5026.0f }, start{ 4221.0f, -5093.0f };
    constexpr float KEPT = 43.2f;
    auto const wall = [](BotPullApproach::Point p)
    {
        return (p.first > 4237.0f && p.second < -5073.0f) || (p.first > 4205.0f && p.first < 4240.0f && p.second > -5086.0f && p.second < -5070.0f);
    };
    BotPullApproach::FloorStep const floor = [&](BotPullApproach::Point from, BotPullApproach::Floor const&, BotPullApproach::Point to, BotPullApproach::Floor& end)
    {
        end = {};
        return !wall(from) && !wall(to) && !wall({ (from.first + to.first) / 2.0f, (from.second + to.second) / 2.0f });
    };
    auto const walk = [&](bool notesFloor)
    {
        BotPullApproach::Point at = start;
        std::vector<BotPullApproach::Point> left;
        for (uint32 step = 0; step < 40; ++step)
        {
            if (std::hypot(at.first - goal.first, at.second - goal.second) < 3.0f)
                return step;
            float const yd = std::hypot(at.first - creature.first, at.second - creature.second);
            std::vector<BotPullApproach::Threat> const met{ { creature.first, creature.second, KEPT, 1 } };
            std::optional<BotPullApproach::Point> to;
            bool over = false;
            for (BotPullApproach::Point const& p : RoundPoints({ { at.first, at.second, 0.0f }, { goal.first, goal.second, 0.0f } }, met, {}, 2.0f))
                if (!to && !LeadsBack(left, p) && !wall(p))
                    to = p;
            if (!to)
            {
                over = true;
                BotPullApproach::RoundWay const round = BotPullApproach::Round(at, 0.0f, goal,
                    { { creature.first, creature.second, std::min(KEPT, yd - 0.1f), 1 } }, floor, FloorSearch());
                if (!round.Found)
                    return 1000u;
                for (BotPullApproach::WalkPoint const& p : round.Waypoints)
                    if (!to && std::hypot(p.X - at.first, p.Y - at.second) > 2.0f)
                        to = BotPullApproach::Point{ p.X, p.Y };
                if (!to)
                    to = goal;
            }
            if (!over || notesFloor)
                left.push_back(at);
            at = *to;
        }
        return 999u;
    };
    CHECK(walk(true) < 40);
    // Without the place the floor way began at it walks between the two points for ever.
    CHECK(walk(false) == 999);
}

TEST_CASE("Way: the yards kept from a creature give way to its own reach where they leave the puller no way", "[botway]")
{
    CHECK(KeepsYards(false, 0));
    CHECK_FALSE(KeepsYards(true, 1000));
    CHECK_FALSE(KeepsYards(true, KEPT_OFF_MS - 1));
    CHECK(KeepsYards(true, KEPT_OFF_MS));
}

TEST_CASE("Way: a point back along the walk leads past no creature the walk meets", "[botway]")
{
    auto const any = [](Body const&, BotPatrolRules::TrackPoint const&, Step const&) { return true; };
    Body stander;
    stander.Id = 1;
    stander.Radius = 20.0f;
    stander.Places = { { 60.0f, 0.0f, 0.0f, 0.0f } };
    std::vector<Body> const bodies{ stander };
    Step const goal{ 200.0f, 0.0f, 0.0f };
    Meeting const met = FirstMeeting(std::vector<Step>{ { 2.0f, 0.0f, 0.0f }, goal }, 7.0f, bodies, any);
    REQUIRE(met.Body == 0);
    // Six yards back the creature lies beyond the yards looked at: the member let go there comes back to where it met it.
    std::vector<Step> const back{ { -4.0f, 0.0f, 0.0f }, goal };
    CHECK(FirstMeeting(back, 7.0f, bodies, any).Body < 0);
    CHECK(FirstMeeting(back, 7.0f, bodies, any, 0.0f, TrailLookYd(6.0f, met.AtYd)).Body == 0);
    // A point from which the walk goes by at the side leads past it.
    std::vector<Step> const side{ { 20.0f, 30.0f, 0.0f }, { 100.0f, 30.0f, 0.0f }, goal };
    CHECK(FirstMeeting(side, 7.0f, bodies, any, 0.0f, TrailLookYd(35.0f, met.AtYd)).Body < 0);
}

TEST_CASE("Way: the margins taken off for the tank's trail end at the creature's own reach", "[botway]")
{
    // The tank passed 17 yards off a creature that notices at 16.5: a trail point behind that leads 15.4 yards by it.
    Body spirit = Standing(11000593, 0.0f, 0.0f, 17.0f);
    spirit.ReachYd = 16.5f;
    std::vector<Step> const nearer{ { -30.0f, 15.4f, 0.0f }, { 30.0f, 15.4f, 0.0f } };
    CHECK(FirstMeeting(nearer, 7.0f, { spirit }, Always, MARGIN_YD).Body == 0);
    std::vector<Step> const tanks{ { -30.0f, 17.1f, 0.0f }, { 30.0f, 17.1f, 0.0f } };
    CHECK(FirstMeeting(tanks, 7.0f, { spirit }, Always, MARGIN_YD).Body < 0);
    // Where the margin is whole it is taken off as before.
    spirit.Radius = 21.5f;
    CHECK(spirit.Less(MARGIN_YD) == Catch::Approx(19.5f));
    CHECK(spirit.Less(0.5f) == Catch::Approx(21.0f));
    // A radius that is less than the reach already (a walk that starts inside it) is not widened.
    spirit.Radius = 12.0f;
    CHECK(spirit.Less(MARGIN_YD) == Catch::Approx(12.0f));
}

TEST_CASE("Way: a member that finds no place free of a patrol takes the one it passes farthest from", "[botway]")
{
    // The patrol comes along the x axis at 2.5 yd/s, its radius is 19.5 yards.
    Body const patrol{ 11000565, 19.5f, { { 22.0f, 0.0f, 0.0f, 0.0f }, { -8.0f, 0.0f, 12.0f, 0.0f } } };
    float const here = PatrolClearance({ patrol }, { 0.0f, 0.0f, 0.0f }, STAND_FREE_SEC);
    float const aside = PatrolClearance({ patrol }, { 0.0f, 12.0f, 0.0f }, STAND_FREE_SEC);
    CHECK(here < -17.0f);
    CHECK(aside < 0.0f);
    CHECK(StepsBack(here, aside));
    CHECK_FALSE(StepsBack(aside, aside + 2.0f));
    CHECK(PatrolClearance({ patrol }, { 0.0f, 25.0f, 0.0f }, STAND_FREE_SEC) > 0.0f);
    // Standing creatures and other floors do not count.
    CHECK(PatrolClearance({ Standing(1, 0.0f, 0.0f, 10.0f) }, { 0.0f, 0.0f, 0.0f }, STAND_FREE_SEC) > 1000.0f);
    CHECK(PatrolClearance({ patrol }, { 0.0f, 0.0f, 20.0f }, STAND_FREE_SEC) > 1000.0f);
}

TEST_CASE("Way: summons are not called where a creature nobody has pulled notices them", "[botway]")
{
    Body spirit = Standing(11000593, 0.0f, 0.0f, 21.5f);
    spirit.ReachYd = 16.5f;
    CHECK(SummonsWake({ spirit }, { 19.0f, 0.0f, 0.0f }, 3.0f, 8.0f));
    CHECK_FALSE(SummonsWake({ spirit }, { 20.0f, 0.0f, 0.0f }, 3.0f, 8.0f));
    CHECK_FALSE(SummonsWake({ spirit }, { 5.0f, 0.0f, 20.0f }, 3.0f, 8.0f));
    // A patrol counts where it walks while they stand there.
    Body patrol{ 11000565, 19.5f, { { 40.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 16.0f, 0.0f } } };
    patrol.ReachYd = 16.5f;
    CHECK(SummonsWake({ patrol }, { 5.0f, 0.0f, 0.0f }, 3.0f, 8.0f));
    CHECK_FALSE(SummonsWake({ patrol }, { 5.0f, 0.0f, 0.0f }, 3.0f, 2.0f));
}

TEST_CASE("Way: a strike round a creature on its straight run reaches the ones it passes", "[botway]")
{
    Body stands = Standing(1, 30.0f, 10.0f, 10.5f);
    stands.ReachYd = 1.5f;
    std::vector<Step> const run{ { 0.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f } };
    // Its place and its body count, not its aggro range.
    CHECK(StruckOnWay(run, 7.0f, { stands }, 9.0f) == 0);
    CHECK(StruckOnWay(run, 7.0f, { stands }, 8.0f) < 0);
    // The run ends before it, or passes a floor above it.
    CHECK(StruckOnWay({ { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f } }, 7.0f, { stands }, 9.0f) < 0);
    CHECK(StruckOnWay({ { 0.0f, 0.0f, 30.0f }, { 60.0f, 0.0f, 30.0f } }, 7.0f, { stands }, 9.0f) < 0);
    // Its body is at the far end of the run's last step.
    CHECK(StruckOnWay({ { 0.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f } }, 7.0f, { stands }, 9.0f) == 0);
    CHECK(StruckOnWay(run, 7.0f, {}, 9.0f) < 0);
}

TEST_CASE("BotWayRules: a creature runs after a walker, not straight to where the walk ends", "[bots][way]")
{
    // The walker goes 60 yd down from 40 yd ahead of the creature; one that waits stands 20 yd off its way, inside the corner.
    std::vector<Step> const way{ { 40.0f, 0.0f, 0.0f }, { 40.0f, -60.0f, 0.0f } };
    Step const from{ 0.0f, 0.0f, 0.0f };
    Body stands;
    stands.Places = { { 14.0f, -32.0f, 0.0f, 0.0f } };
    CHECK(StruckOnWay({ from, way.back() }, 7.0f, { stands }, 12.0f) == 0);
    std::vector<Step> const run = ChaseOf(from, 7.0f, way, 7.0f);
    CHECK(StruckOnWay(run, 7.0f, { stands }, 12.0f) < 0);
    CHECK(run.size() > 10);
    // It ends beside the walker, and one in its real way is struck.
    CHECK(std::hypot(run.back().X - way.back().X, run.back().Y - way.back().Y) <= 7.0f);
    stands.Places = { { 25.0f, -20.0f, 0.0f, 0.0f } };
    CHECK(StruckOnWay(run, 7.0f, { stands }, 12.0f) == 0);
    // A run that only brushes the reach of the strikes is not likely struck, one that stays in it is.
    CHECK(StruckOnWay({ { 0.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f } }, 6.0f, { stands }, 21.0f, 3.0f) < 0);
    CHECK(StruckOnWay({ { 0.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f } }, 6.0f, { stands }, 24.0f, 2.0f) == 0);
    // A walker that stands is run to straight.
    std::vector<Step> const straight = ChaseOf(from, 7.0f, { { 40.0f, 0.0f, 0.0f } }, 7.0f);
    CHECK(std::fabs(straight.back().Y) < 0.01f);
    CHECK(straight.back().X > 35.0f);
}

TEST_CASE("Way: the healer of a member that falls out of its reach goes on through a patrol", "[botway]")
{
    CHECK(PassesPatrol(true, true, 81.0f, 40.0f, 30.0f, 5.0f, 12.0f));
    CHECK_FALSE(PassesPatrol(true, true, 39.0f, 40.0f, 30.0f, 5.0f, 12.0f));
    CHECK_FALSE(PassesPatrol(true, false, 81.0f, 40.0f, 30.0f, 5.0f, 12.0f));
    CHECK_FALSE(PassesPatrol(false, true, 81.0f, 40.0f, 30.0f, 5.0f, 12.0f));
    // The member lives through the wait.
    CHECK_FALSE(PassesPatrol(true, true, 81.0f, 40.0f, 30.0f, 30.0f, 12.0f));
    CHECK(LastsSec(60.0f, 30.0f, 3.0f) == Catch::Approx(6.0f));
    CHECK(LastsSec(5.0f, 0.0f, 3.0f) > 1000.0f);
    // A tank in full health and a damage dealer that loses half of its own in six seconds.
    CHECK_FALSE(PassesPatrol(true, true, 74.0f, 40.0f, 100.0f, LastsSec(100.0f, 10.0f, 6.0f), 12.0f));
    CHECK(PassesPatrol(true, true, 74.0f, 40.0f, 45.0f, LastsSec(45.0f, 50.0f, 6.0f), 12.0f));
    // One struck hard in good health is not falling: the patrol the healer would bring along is worse than the wait.
    CHECK_FALSE(PassesPatrol(true, true, 74.0f, 40.0f, 75.0f, LastsSec(75.0f, 50.0f, 6.0f), 12.0f));
}

TEST_CASE("Way: a member goes on past the point of the trail that lies in a creature's reach", "[botway]")
{
    using namespace BotWayRules;
    // The puller ran by inside the reach of a creature it was gone from before it noticed.
    std::vector<Step> const trail{ { 0.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }, { 15.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, { 30.0f, -5.0f, 0.0f } };
    std::vector<Body> const bodies{ Standing(1, 12.0f, 10.0f, 11.0f) };
    CHECK(PastReach(trail, trail[2], bodies, Always) == 4);
    CHECK(PastReach(trail, { 14.0f, 1.0f, 0.0f }, bodies, Always) == 4);
    // Out of its reach, off the trail, or seen by nobody there: the walk stays as it is.
    CHECK(PastReach(trail, trail[1], bodies, Always) == -1);
    CHECK(PastReach(trail, { 12.0f, 12.0f, 0.0f }, bodies, Always) == -1);
    CHECK(PastReach(trail, trail[2], bodies, [](auto const&, auto const&, auto const&) { return false; }) == -1);
    // The puller itself is still in reach of one: no point is free yet.
    CHECK(PastReach({ trail.begin(), trail.begin() + 4 }, trail[2], bodies, Always) == -1);
    // Nor to a point another creature reaches.
    CHECK(PastReach(trail, trail[2], { bodies[0], Standing(2, 21.0f, 4.0f, 6.0f) }, Always) == 5);
}

TEST_CASE("Way: the waits before one creature add up over the walks back between them", "[botway]")
{
    using namespace BotWayRules;
    ShutClock clock;
    uint32 now = 1000;
    // It stands for two seconds, walks back up the tank's walk for four, and stands there again.
    for (uint32 stay = 0; stay < 2; ++stay, now += 4000)
        for (uint32 until = now + WALKED_AFTER_MS; now < until; now += 400)
            clock.Note(now, stay ? 5.0f : 0.0f, 0.0f);
    CHECK(clock.SinceMs == 1000);
    clock.Note(now, 0.0f, 0.0f);
    CHECK(now - clock.SinceMs >= HoldMaxMs(false, false));
}

TEST_CASE("Way: the second a patrol has walked out of a member's way", "[botway]")
{
    // It crosses the way at 20 yd from the left to the right, at two and a half yards a second.
    Body patrol{ 1, 10.0f, { { 20.0f, -10.0f, 0.0f, 0.0f }, { 20.0f, 65.0f, 30.0f, 0.0f } } };
    std::vector<Step> const way{ { 0.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 0.0f } };
    CHECK(FirstMeeting(way, 7.0f, { patrol }, Always).Body == 0);
    float const sec = ClearsSec(way, 7.0f, { patrol }, Always, 20.0f);
    CHECK(sec > 4.0f);
    CHECK(sec < 9.0f);
    CHECK(ClearsSec(way, 7.0f, {}, Always, 20.0f) == 0.0f);
    CHECK(ClearsSec(way, 7.0f, { Standing(2, 20.0f, 0.0f, 10.0f) }, Always, 20.0f) == -1.0f);
}

TEST_CASE("Way: a member that is attacked stands before a patrol and lets it go by", "[botway]")
{
    CHECK_FALSE(AttackedGoesOn(true, true, 5.0f, 0));
    CHECK(AttackedGoesOn(true, true, 5.0f, HOLD_ATTACKED_MS));
    CHECK(AttackedGoesOn(true, false, 20.0f, 0));
    CHECK(AttackedGoesOn(false, true, 5.0f, 0));
    CHECK_FALSE(AttackedGoesOn(false, false, 5.0f, 60000));
}

TEST_CASE("Way: called fighters wake a creature by their own size, on their way and beside their target", "[botway]")
{
    Body spirit = Standing(1, 0.0f, 0.0f, 21.5f);
    spirit.ReachYd = 16.5f;
    Step const far{ 60.0f, 0.0f, 0.0f };
    // Beside the caster: 16.5 yd, 3 for where they appear, 1 of slack.
    CHECK(CalledWake({ spirit }, { 20.0f, 0.0f, 0.0f }, far, { 3.0f, 0.0f, true }, 8.0f));
    CHECK_FALSE(CalledWake({ spirit }, { 21.0f, 0.0f, 0.0f }, far, { 3.0f, 0.0f, true }, 8.0f));
    // A larger one that appears further off is noticed from further.
    CHECK(CalledWake({ spirit }, { 23.0f, 0.0f, 0.0f }, far, { 5.0f, 1.7f, true }, 8.0f));
    CHECK_FALSE(CalledWake({ spirit }, { 24.5f, 0.0f, 0.0f }, far, { 5.0f, 1.7f, true }, 8.0f));
    // The way to a target on the creature's other side, and the target's own place.
    CHECK(CalledWake({ spirit }, { -30.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, true }, 8.0f));
    CHECK(CalledWake({ spirit }, { 40.0f, 0.0f, 0.0f }, { 15.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, true }, 8.0f));
    CHECK_FALSE(CalledWake({ spirit }, { 40.0f, 0.0f, 0.0f }, { 15.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, false }, 8.0f));
    CHECK_FALSE(CalledWake({ spirit }, { 40.0f, 0.0f, 20.0f }, { 15.0f, 0.0f, 20.0f }, { 3.0f, 0.0f, true }, 8.0f));
    // A patrol that comes by the target while they fight it.
    Body patrol{ 2, 19.5f, { { 60.0f, 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 8.0f, 0.0f } } };
    patrol.ReachYd = 16.5f;
    CHECK(CalledWake({ patrol }, { -20.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, true }, 8.0f));
    CHECK_FALSE(CalledWake({ patrol }, { -20.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, true }, 4.0f));
}

TEST_CASE("Way: a totem stands for its whole time where a patrol comes by", "[botway]")
{
    Body patrol{ 1, 19.5f, { { 60.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 24.0f, 0.0f } } };
    patrol.ReachYd = 16.5f;
    CHECK(SummonsWake({ patrol }, { 10.0f, 0.0f, 0.0f }, PUT_DOWN_YD, 18.0f));
    CHECK_FALSE(SummonsWake({ patrol }, { 10.0f, 0.0f, 0.0f }, PUT_DOWN_YD, 8.0f));
    CHECK_FALSE(SummonsWake({ patrol }, { 10.0f, 19.0f, 0.0f }, PUT_DOWN_YD, 18.0f));
}

TEST_CASE("BotWayRules: a member shot at out of every healer's reach does not wait for a patrol", "[bots][way]")
{
    CHECK(LeavesAlone(true, true, true, true, 60.0f));
    CHECK_FALSE(LeavesAlone(true, true, true, true, 90.0f));
    CHECK_FALSE(LeavesAlone(true, true, true, false, 60.0f));
    CHECK_FALSE(LeavesAlone(true, true, false, true, 60.0f));
    CHECK_FALSE(LeavesAlone(true, false, true, true, 60.0f));
    CHECK_FALSE(LeavesAlone(false, true, true, true, 60.0f));
}

TEST_CASE("BotWayRules: a patrol comes to a place in the seconds a member stands there", "[bots][way]")
{
    // It walks 5 yd a second along x and is beside the place from second 6 to 14.
    Body patrol;
    patrol.Radius = 25.0f;
    patrol.ReachYd = 20.0f;
    patrol.Places = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 20.0f, 0.0f } };
    CHECK_FALSE(PatrolComes({ patrol }, { 50.0f, 0.0f, 0.0f }, 0.0f, 5.0f));
    CHECK(PatrolComes({ patrol }, { 50.0f, 0.0f, 0.0f }, 5.0f, 12.0f));
    CHECK_FALSE(PatrolComes({ patrol }, { 50.0f, 0.0f, 0.0f }, 15.0f, 20.0f));
    // A creature that stands is no patrol.
    CHECK_FALSE(PatrolComes({ { 2, 15.0f, { { 50.0f, 0.0f, 0.0f, 0.0f } } } }, { 50.0f, 0.0f, 0.0f }, 0.0f, 20.0f));
}

TEST_CASE("Way rules: a way out of a sleeper's notice does not enter it", "[BotWayRules]")
{
    CHECK(BotWayRules::EntersNotice(5.0f, -0.5f, 5.0f));
    CHECK_FALSE(BotWayRules::EntersNotice(5.0f, 0.5f, 5.0f));
    CHECK_FALSE(BotWayRules::EntersNotice(-2.2f, -2.2f, 5.0f));
    CHECK_FALSE(BotWayRules::EntersNotice(-2.2f, -0.5f, 5.0f));
    CHECK_FALSE(BotWayRules::EntersNotice(-2.6f, -3.6f, 5.0f));     // the way out bends nearer first, clear of the aggro radius
    CHECK(BotWayRules::EntersNotice(-2.6f, -4.2f, 5.0f));           // it would wake the sleeper
    CHECK_FALSE(BotWayRules::EntersNotice(-4.5f, -4.5f, 5.0f));     // from inside the aggro radius' edge: out, not nearer
    CHECK(BotWayRules::EntersNotice(-4.5f, -4.8f, 5.0f));
    CHECK_FALSE(BotWayRules::EntersNotice(0.88f, -0.5f, 5.0f));     // from the notice's edge as from inside it
    CHECK(BotWayRules::EntersNotice(0.88f, -4.2f, 5.0f));
    CHECK(BotWayRules::EntersNotice(1.0f, -0.5f, 5.0f));
}

TEST_CASE("Way rules: what a creature of the fight summoned is no sleeper", "[BotWayRules]")
{
    BotWayRules::Bystander near;
    near.Aggressive = true;
    CHECK(BotWayRules::MayBeWoken(near));
    near.SummonedByCreature = near.SummonerInCombat = near.SummonerHostile = true;
    CHECK_FALSE(BotWayRules::MayBeWoken(near));
    near.SummonerInCombat = false;
    CHECK(BotWayRules::MayBeWoken(near));       // its summoner sleeps too
    near.SummonerInCombat = true;
    near.SummonerHostile = false;
    CHECK(BotWayRules::MayBeWoken(near));
    near = {};
    CHECK_FALSE(BotWayRules::MayBeWoken(near));     // it attacks nobody by itself
    near.Aggressive = true;
    near.InCombat = true;
    CHECK_FALSE(BotWayRules::MayBeWoken(near));
}
