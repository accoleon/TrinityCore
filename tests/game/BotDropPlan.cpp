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

#include "BotDropPlan.h"
#include <chrono>

using namespace BotDropPlan;

namespace
{
    constexpr float AREA = 8.0f;

    /// A round floor of `radius` yards about the origin.
    Floor Round(float radius)
    {
        Floor floor;
        floor.Side = 2 * int32_t(radius / floor.StepYd) + 1;
        floor.X0 = floor.Y0 = -floor.StepYd * float(floor.Side / 2);
        for (int32_t j = 0; j < floor.Side; ++j)
            for (int32_t i = 0; i < floor.Side; ++i)
                floor.Cells.push_back(Yd(floor.CentreOf(i, j), {}) <= radius);
        return floor;
    }

    Need Three()
    {
        Need need;
        need.AreaYd = AREA;
        need.TouchYd = 3.0f;
        for (Point const at : { Point{ 14.0f, 1.0f }, Point{ 15.0f, -1.0f }, Point{ 16.0f, 0.0f } })
        {
            Bearer bearer;
            bearer.At = at;
            bearer.ReachYd = 24.0f;
            need.Bearers.push_back(bearer);
        }
        need.Members = { { 4.0f, 0.0f }, { -8.0f, 0.0f } };
        need.Keep = { { { 10.0f, 0.0f }, 10.9f, 2.0f } };
        need.Lanes = { { { 10.0f, 0.0f }, 3.14159265f, 24.0f, 7.0f } };
        return need;
    }

    /// Every bound a spot has to keep, with each bearer `Config::StopYd` short of it.
    void CheckClear(Need const& need, std::vector<Spot> const& spots)
    {
        Config const config;
        for (std::size_t a = 0; a < spots.size(); ++a)
        {
            REQUIRE(spots[a].Found);
            CHECK(spots[a].WalkYd <= need.Bearers[a].ReachYd);
            for (std::size_t b = a + 1; b < spots.size(); ++b)
                CHECK(Yd(spots[a].At, spots[b].At) - 2.0f * config.StopYd > need.AreaYd);
            for (Point const standing : need.Standing)
                CHECK(Yd(spots[a].At, standing) - config.StopYd > need.AreaYd);
            for (Point const member : need.Members)
                CHECK(Yd(spots[a].At, member) - config.StopYd > need.AreaYd);
        }
    }
}

TEST_CASE("Drops: the bearers of one cast stand out of each other's area, the members' and the lane", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need const need = Three();
    std::vector<Spot> const spots = Plan(floor, need);
    CheckClear(need, spots);
    for (Spot const& spot : spots)
        CHECK_FALSE(InLane(need.Lanes.front(), spot.At, 0.0f));
}

TEST_CASE("Drops: six casts stay clear of what stands and leave more floor than drops apart would", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need need = Three();
    for (uint32_t cast = 0; cast < 6; ++cast)
    {
        // Two casts a cycle; the creatures of the cycle before the last are gone.
        if (cast >= 4 && cast % 2 == 0)
            need.Standing.erase(need.Standing.begin(), need.Standing.begin() + 6);
        std::vector<Spot> const spots = Plan(floor, need);
        CheckClear(need, spots);
        for (Spot const& spot : spots)
            need.Standing.push_back(spot.At);
        float const apart = 1.0f - float(need.Standing.size()) * AREA * AREA / (30.0f * 30.0f);
        CHECK(FreeShare(floor, need.Standing, AREA) > apart);
    }
}

TEST_CASE("Drops: the walk goes round a standing creature", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need need;
    need.AreaYd = AREA;
    need.TouchYd = 3.0f;
    need.Bearers.resize(1);
    need.Bearers[0].ReachYd = 24.0f;
    need.Standing = { { 5.0f, 0.0f } };
    std::vector<Spot> const spots = Plan(floor, need);
    CheckClear(need, spots);
    CHECK(WalkPassesYd({}, spots[0].At, need.Standing[0]) > need.TouchYd);
}

TEST_CASE("Drops: a bearer keeps to its anchor, and one without a spot leaves the others theirs", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need need = Three();
    need.Bearers[0].HasAnchor = true;
    need.Bearers[0].Anchor = { 14.0f, 12.0f };
    need.Bearers[0].AnchorYd = 6.0f;
    std::vector<Spot> spots = Plan(floor, need);
    CheckClear(need, spots);
    CHECK(Yd(spots[0].At, need.Bearers[0].Anchor) <= 6.0f);

    need.Bearers[0].ReachYd = 0.1f;
    spots = Plan(floor, need);
    CHECK_FALSE(spots[0].Found);
    CHECK(spots[1].Found);
    CHECK(spots[2].Found);
}

TEST_CASE("Drops: a spot the world refuses is planned again, all of them together", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need const need = Three();
    auto const off = [](std::size_t, Point at) { return Yd(at, { 20.0f, 0.0f }) > 10.0f; };
    std::vector<Spot> const spots = PlanUsable(floor, need, Config(), off);
    CheckClear(need, spots);
    for (Spot const& spot : spots)
        CHECK(off(0, spot.At));

    for (Spot const& spot : PlanUsable(floor, need, Config(), [](std::size_t, Point) { return false; }))
        CHECK_FALSE(spot.Found);
    CHECK(PlanUsable(Floor(), need, Config(), off).size() == 3);
}

TEST_CASE("Drops: a bearer walks on past the places the fight moves to", "[botdropplan]")
{
    Floor const floor = Round(30.0f);
    Need need;
    need.AreaYd = AREA;
    need.TouchYd = 3.0f;
    need.Bearers.resize(1);
    need.Bearers[0].At = { 10.0f, 0.0f };
    need.Bearers[0].ReachYd = 40.0f;
    std::vector<Point> const later = { { 0.0f, 0.0f }, { -8.0f, 0.0f } };
    for (Point const place : later)
        need.Keep.push_back({ place, 14.0f, 4.0f });
    std::vector<Spot> const spots = Plan(floor, need);
    CheckClear(need, spots);
    for (Point const place : later)
        CHECK(Yd(spots[0].At, place) > 14.0f);
}

TEST_CASE("Drops: two creatures that strike at a touch stand far enough apart for a way between them", "[botdropplan]")
{
    Floor const floor = Round(33.0f);
    Config const config;
    Config closing;
    closing.ClosedYd = 0.0f;
    float const open = OpenGapYd(3.0f, config);
    CHECK(std::fabs(open - 10.5f) < 0.01f);
    auto const closed = [&](Config const& with)
    {
        Need need = Three();
        uint32_t gaps = 0;
        for (uint32_t cast = 0; cast < 4; ++cast)
        {
            std::vector<Spot> const spots = Plan(floor, need, with);
            CheckClear(need, spots);
            for (Spot const& spot : spots)
                need.Standing.push_back(spot.At);
        }
        for (std::size_t a = 0; a < need.Standing.size(); ++a)
            for (std::size_t b = a + 1; b < need.Standing.size(); ++b)
                gaps += Yd(need.Standing[a], need.Standing[b]) < open;
        return gaps;
    };
    CHECK(closed(config) <= 2);
    CHECK(closed(closing) >= 6);
    // Without a touch the area alone counts.
    CHECK(ClosedCost({}, { { 5.0f, 0.0f } }, 0.0f, config) == 0.0f);
    CHECK(ClosedCost({}, { { 5.0f, 0.0f }, { 11.0f, 0.0f } }, 3.0f, config) == config.ClosedYd);
}
