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
#include "BotCorridorRules.h"
#include "BotLedgeRules.h"
#include <limits>

using namespace BotCorridorRules;

namespace
{
    // Pull 1 walks east to (50, 0), pull 2 north from there to a stand at (50, 60); pull 4 goes on from it.
    Corridors Example()
    {
        return Build({ { 7, 1, 2, Kind::Stand, 0, 50.0f, 60.0f, 0.0f, 10.0f }, { 7, 1, 1, Kind::To, 1, 50.0f, 0.0f, 0.0f, 5.0f },
            { 7, 1, 1, Kind::To, 0, 15.0f, 0.0f, 0.0f, 5.0f }, { 7, 1, 2, Kind::To, 0, 50.0f, 40.0f, 0.0f, 5.0f },
            { 7, 1, 4, Kind::To, 0, 90.0f, 60.0f, 0.0f, 5.0f }, { 7, 2, 1, Kind::To, 0, 500.0f, 0.0f, 0.0f, 5.0f } }, { { 7, 1, 99, 34.0f } });
    }
}

TEST_CASE("The corridor joins a pull's walk to the place before it", "[Bots][Corridor]")
{
    Corridors const all = Example();
    REQUIRE(all.size() == 2);
    Corridor const& corridor = *all.at({ 7, 1 });
    CHECK(corridor.Avoid.at(99) == 34.0f);
    std::vector<Stretch> const whole = Window(corridor, 0, 9);
    CHECK(OutsideYd(whole, 25.0f, 4.0f) == 0.0f);
    CHECK(OutsideYd(whole, 25.0f, 9.0f) == Catch::Approx(4.0f));
    CHECK(OutsideYd(whole, 50.0f, 25.0f) == 0.0f);
    CHECK(OutsideYd(whole, 70.0f, 60.0f) == 0.0f);
    CHECK(OutsideYd({}, 0.0f, 0.0f) > 1000.0f);
    // A window holds the pulls asked for alone.
    CHECK(OutsideYd(Window(corridor, 1, 1), 50.0f, 25.0f) > 0.0f);
    CHECK(NextPull(corridor, 2) == 4);
    CHECK(NextPull(corridor, 4) == 4);
    CHECK(PullBefore(corridor, 4) == 2);
    CHECK(PullBefore(corridor, 1) == 1);
}

TEST_CASE("A walk stays in the corridor, joins it from outside and leaves it at its end", "[Bots][Corridor]")
{
    std::vector<Stretch> const way = Window(*Example().at({ 7, 1 }), 1, 2);
    CHECK(StepStays(way, 20.0f, 0.0f, 23.0f, 3.0f, 50.0f, 50.0f));
    CHECK(StepStays(way, 20.0f, 4.0f, 20.0f, 5.0f + SLACK_YD, 50.0f, 50.0f));
    CHECK_FALSE(StepStays(way, 20.0f, 9.0f, 20.0f, 12.0f, 50.0f, 50.0f));
    CHECK(StepStays(way, 20.0f, 20.0f, 20.0f, 17.0f, 50.0f, 50.0f));
    CHECK_FALSE(StepStays(way, 20.0f, 17.0f, 20.0f, 20.0f, 50.0f, 50.0f));
    CHECK(StepStays(way, 40.0f, 50.0f, 37.0f, 50.0f, 35.0f, 50.0f));
}

TEST_CASE("Each departure from the corridor has a reason", "[Bots][Corridor]")
{
    Kind kind = Kind::To;
    CHECK((KindOf("stand", kind) && kind == Kind::Stand));
    CHECK_FALSE(KindOf("else", kind));
    CHECK(std::string_view(LeaveReason({ .Errand = true, .Regroup = true })) == "regroup");
    CHECK(std::string_view(LeaveReason({ .Errand = true, .NoWay = true })) == "errand");
    CHECK(std::string_view(LeaveReason({ .Fights = true, .NoWay = true })) == "fight");
    CHECK(std::string_view(LeaveReason({ .NoWay = true })) == "no_way");
    CHECK(std::string_view(LeaveReason({})) == "unplanned");
}

TEST_CASE("A way that turns back on itself is not cut across", "[Bots][Corridor]")
{
    // East along y 0 to x 30, over to y 30 and back west: the arms lie 30 yards apart.
    Corridors const all = Build({ { 7, 1, 1, Kind::To, 0, 0.0f, 0.0f, 0.0f, 3.0f }, { 7, 1, 1, Kind::To, 1, 30.0f, 0.0f, 0.0f, 3.0f },
        { 7, 1, 1, Kind::To, 2, 30.0f, 30.0f, 0.0f, 3.0f }, { 7, 1, 1, Kind::To, 3, 0.0f, 30.0f, 0.0f, 3.0f } }, {});
    std::vector<Stretch> const way = Window(*all.at({ 7, 1 }), 1, 1);
    CHECK_FALSE(StepStays(way, 0.0f, 6.0f, 0.0f, 9.0f, 0.0f, 30.0f));
    CHECK(StepStays(way, 0.0f, 0.0f, 3.0f, 0.0f, 0.0f, 30.0f));
    CHECK(StepStays(way, 30.0f, 12.0f, 30.0f, 15.0f, 0.0f, 30.0f));
    // A long stretch without a place between its ends is wide.
    Corridors const gap = Build({ { 7, 1, 1, Kind::To, 0, 0.0f, 0.0f, 0.0f, 3.0f }, { 7, 1, 1, Kind::To, 1, 80.0f, 0.0f, 0.0f, 3.0f } }, {});
    CHECK(OutsideYd(Window(*gap.at({ 7, 1 }), 1, 1), 40.0f, 20.0f) == 0.0f);
}

TEST_CASE("Giving up a way round never leads through a pack that is on no pull", "[Bots][Corridor]")
{
    CHECK_FALSE(MayWalkThrough(true, false, false));
    CHECK_FALSE(MayWalkThrough(true, false, true));
    CHECK_FALSE(MayWalkThrough(true, true, true));
    CHECK(MayWalkThrough(true, true, false));
    CHECK(MayWalkThrough(false, false, false));
}

TEST_CASE("The tank waits for members a patrol holds", "[Bots][Corridor]")
{
    CHECK(WaitsForMembers(true, false, 0));
    CHECK_FALSE(WaitsForMembers(false, false, 0));
    CHECK_FALSE(WaitsForMembers(true, true, 0));
    CHECK_FALSE(WaitsForMembers(true, false, MEMBERS_WAIT_MS));
    // For the healer out of its heal reach longer.
    CHECK(WaitsForMembers(true, false, MEMBERS_WAIT_MS, true));
    CHECK_FALSE(WaitsForMembers(true, false, HEALER_WAIT_MS, true));
    CHECK_FALSE(WaitsForMembers(true, true, 0, true));
}

namespace
{
    // An upper floor at 100 up to x 45, a lower one at \a low from x 52 on, and a walk of \a walkYd round between them.
    BotLedgeRules::Ground TwoFloors(float low, float walkYd)
    {
        using namespace BotLedgeRules;
        Ground ground;
        ground.Step = [low](Point from, Floor const&, Point to, Floor& end)
        {
            end.Z = to.first <= 45.0f ? 100.0f : low;
            return (from.first <= 45.0f && to.first <= 45.0f) || (from.first >= 52.0f && to.first >= 52.0f);
        };
        ground.At = [low](Point at, float topZ, float bottomZ, Floor& floor)
        {
            floor.Z = at.first <= 45.0f ? 100.0f : low;
            return (at.first <= 45.0f || at.first >= 52.0f) && floor.Z <= topZ && floor.Z >= bottomZ;
        };
        ground.Clear = [](Drop const&) { return true; };
        ground.WalkYd = [walkYd](Drop const&) { return walkYd; };
        return ground;
    }
}

TEST_CASE("A corridor's fall to a floor that is not joined is a ledge", "[Bots][Corridor]")
{
    using namespace BotLedgeRules;
    constexpr float NoWalk = std::numeric_limits<float>::infinity();
    // The recorded point past the edge lies in the air of the fall.
    Stretch const falls{ { 38.0f, 0.0f, 4.0f, 101.0f }, { 49.0f, 0.0f, 3.0f, 93.0f } };
    Drop drop;
    REQUIRE(Find(falls, TwoFloors(88.0f, NoWalk), drop));
    CHECK(drop.From.X == Catch::Approx(45.0f).margin(0.5f));
    CHECK(drop.From.Z == 100.0f);
    CHECK(drop.To.X >= 52.0f);
    CHECK(drop.To.X <= 54.0f);
    CHECK(drop.To.Z == 88.0f);
    // A far longer walk leaves it one, a walk about as long as the jump does not.
    CHECK(Find(falls, TwoFloors(88.0f, 90.0f), drop));
    CHECK_FALSE(Find(falls, TwoFloors(88.0f, 20.0f), drop));
    // Neither does a fall that costs health, a step, a line that does not fall, or something in the way.
    CHECK_FALSE(Find(falls, TwoFloors(80.0f, NoWalk), drop));
    CHECK_FALSE(Find(falls, TwoFloors(98.0f, NoWalk), drop));
    CHECK_FALSE(Find({ falls.From, { 49.0f, 0.0f, 3.0f, 100.0f } }, TwoFloors(88.0f, NoWalk), drop));
    CHECK_FALSE(Find({ falls.To, falls.From }, TwoFloors(88.0f, NoWalk), drop));
    Ground walled = TwoFloors(88.0f, NoWalk);
    walled.Clear = [](Drop const&) { return false; };
    CHECK_FALSE(Find(falls, walled, drop));
    // A crest or a shelf no floor leads to is none, nor is one the recorded line's own floors do not lead to and on from.
    Ground crest = TwoFloors(88.0f, NoWalk);
    crest.Step = [](Point from, Floor const&, Point to, Floor& end)
    {
        end.Z = 100.0f;
        return from.second == 0.0f && to.second == 0.0f && to.first > from.first && to.first <= 45.0f;
    };
    CHECK_FALSE(Find(falls, crest, drop));
    Ground apart = TwoFloors(88.0f, NoWalk);
    apart.Joined = [](Drop const&) { return false; };
    CHECK_FALSE(Find(falls, apart, drop));
    // The next place aside is taken where the first one is a crest.
    apart.Joined = [](Drop const& at) { return at.From.Y > 1.0f; };
    REQUIRE(Find(falls, apart, drop));
    CHECK(drop.From.Y == Catch::Approx(2.0f));
    // A slope the floor leads down is walked.
    Ground slope = TwoFloors(88.0f, NoWalk);
    slope.Step = [](Point, Floor const&, Point to, Floor& end) { end.Z = 100.0f - to.first + 38.0f; return true; };
    CHECK_FALSE(Find(falls, slope, drop));
}

TEST_CASE("A ledge is jumped from its edge, once, by a bot whose goal lies below", "[Bots][Corridor]")
{
    using namespace BotLedgeRules;
    Drop const drop{ { 45.0f, 0.0f, 100.0f }, { 53.0f, 0.0f, 88.0f } };
    std::vector<Drop> drops;
    CHECK(Add(drops, drop));
    CHECK_FALSE(Add(drops, { { 46.0f, 1.0f, 100.0f }, { 53.0f, 2.0f, 88.0f } }));
    CHECK(drops.size() == 1);
    CHECK(LandsAt(drops, { 53.0f, 0.0f, 88.0f }) == &drops.front());
    CHECK(LandsAt(drops, { 45.0f, 0.0f, 100.0f }) == nullptr);
    CHECK(NextAt(drop, 44.0f, 1.0f, 100.0f) == Next::Jump);
    CHECK(NextAt(drop, 30.0f, 0.0f, 100.0f) == Next::ToEdge);
    CHECK(NextAt(drop, 53.0f, 0.0f, 88.1f) == Next::Over);
    CHECK(Leads(drop, 20.0f, 0.0f, 101.0f, { 90.0f, 0.0f, 89.0f }, false));
    CHECK_FALSE(Leads(drop, 90.0f, 0.0f, 88.0f, { 20.0f, 0.0f, 101.0f }, true));
    // To a goal back up at the upper floor's height it goes over only when its own walk leads past creatures.
    CHECK_FALSE(Leads(drop, 20.0f, 0.0f, 101.0f, { 150.0f, 0.0f, 100.0f }, false));
    CHECK(Leads(drop, 20.0f, 0.0f, 101.0f, { 150.0f, 0.0f, 100.0f }, true));
    float const over = OverYd(drop, 20.0f, 0.0f, { 90.0f, 0.0f, 89.0f });
    CHECK(Takes(over, 110.0f, false));
    CHECK_FALSE(Takes(over, over + 5.0f, false));
    CHECK(Takes(over, over + 5.0f, true));
}
