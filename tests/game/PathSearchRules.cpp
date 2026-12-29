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

#include "PathSearchRules.h"
#include <functional>
#include <set>
#include <span>
#include <vector>

using namespace PathSearchRules;

namespace
{
    /// A floor of 10-yard squares, 100 to a row; a square of \a Walls is no floor.
    struct Squares
    {
        std::set<int> Walls;
        int Asked = 0;

        static Box BoxOf(int square)
        {
            float const x = float(square % 100) * 10.0f, y = float(square / 100) * 10.0f;
            return { x, y, x + 10.0f, y + 10.0f };
        }

        void Next(int square, std::function<void(int)> const& next)
        {
            ++Asked;
            for (int const other : { square - 1, square + 1, square - 100, square + 100 })
                if (other >= 0 && other < 10000 && std::abs(other % 100 - square % 100) <= 1 && !Walls.contains(other))
                    next(other);
        }

        Reach Within(int from, int to, float maxYd, std::size_t maxPolys = 512)
        {
            Box const a = BoxOf(from), b = BoxOf(to);
            return ReachesWithin(from, to, Spot{ a.MinX + 5.0f, a.MinY + 5.0f }, Spot{ b.MinX + 5.0f, b.MinY + 5.0f }, maxYd, maxPolys, &Squares::BoxOf,
                [this](int square, auto&& next) { Next(square, next); });
        }

        Reach FromEnd(int start, int end, std::size_t maxPolys, std::function<bool(int)> const& whole)
        {
            return JoinedFromEnd(start, end, maxPolys, whole, [this](int square, auto&& next) { Next(square, next); });
        }
    };
}

TEST_CASE("PathSearchRules: the least way through a box", "[PathSearchRules]")
{
    Box const box{ 10.0f, 10.0f, 20.0f, 20.0f };
    REQUIRE(YardsTo(box, { 15.0f, 15.0f }) == 0.0f);
    REQUIRE(YardsTo(box, { 7.0f, 6.0f }) == Catch::Approx(5.0f));
    REQUIRE(LeastWayYd(box, { 0.0f, 15.0f }, { 23.0f, 15.0f }) == Catch::Approx(13.0f));
}

TEST_CASE("PathSearchRules: an end behind a wall is refused from the squares round the walk", "[PathSearchRules]")
{
    Squares floor;
    int const from = 5050, to = 5053;
    REQUIRE(floor.Within(from, from, 0.0f) == Reach::Yes);
    REQUIRE(floor.Within(from, to, 51.0f) == Reach::Yes);

    // A wall of 21 squares between them: the way round it is over 200 yards.
    for (int row = 40; row <= 60; ++row)
        floor.Walls.insert(row * 100 + 52);
    floor.Asked = 0;
    REQUIRE(floor.Within(from, to, 51.0f) == Reach::No);
    REQUIRE(floor.Asked < 60);
    REQUIRE(floor.Within(from, to, 260.0f) == Reach::Yes);

    // More squares than the budget: not known, the path is searched.
    REQUIRE(floor.Within(from, to, 51.0f, 4) == Reach::Unknown);
}

TEST_CASE("PathSearchRules: the floor round a start is collected once for every end", "[PathSearchRules]")
{
    Squares floor;
    // A wall two squares north of 5050 that runs over 41 columns.
    for (int column = 30; column <= 70; ++column)
        floor.Walls.insert(5200 + column);
    auto const joined = [&floor](float maxYd, std::size_t maxPolys)
    {
        return JoinedWithin(5050, Spot{ 505.0f, 505.0f }, maxYd, maxPolys, &Squares::BoxOf, [&floor](int square, auto&& next) { floor.Next(square, next); });
    };
    std::unordered_set<int> const near = joined(40.0f, 512);
    CHECK(near.contains(5150));
    CHECK(near.contains(4750));
    CHECK_FALSE(near.contains(5350));       // past the wall
    CHECK_FALSE(near.contains(4050));       // farther than the walk
    // Whatever it leaves out lies farther than the walk or no walk of that length leads to it.
    for (int square = 4500; square < 5600; ++square)
        if (!near.contains(square) && !floor.Walls.contains(square) && YardsTo(Squares::BoxOf(square), { 505.0f, 505.0f }) <= 40.0f)
            REQUIRE(floor.Within(5050, square, 40.0f) == Reach::No);
    // A longer walk goes round the wall, and more polygons than the count are not known.
    CHECK(joined(260.0f, 4096).contains(5350));
    CHECK(joined(260.0f, 100).empty());
}

TEST_CASE("PathSearchRules: a small part of the floor is known from its own side", "[PathSearchRules]")
{
    Squares floor;
    // A closed ring round the squares 5050 to 5151.
    for (int column = 49; column <= 52; ++column)
        for (int row = 49; row <= 52; ++row)
            if (column == 49 || column == 52 || row == 49 || row == 52)
                floor.Walls.insert(row * 100 + column);
    auto const known = [](int) { return true; };
    REQUIRE(floor.FromEnd(10, 5050, 100, known) == Reach::No);
    REQUIRE(floor.Asked == 4);
    REQUIRE(floor.FromEnd(5151, 5050, 100, known) == Reach::Yes);
    // From the large part's side the budget ends first, and a square beside a missing tile or a one-way link answers nothing.
    REQUIRE(floor.FromEnd(5050, 10, 100, known) == Reach::Unknown);
    REQUIRE(floor.FromEnd(10, 5050, 100, [](int square) { return square != 5151; }) == Reach::Unknown);
}

TEST_CASE("PathSearchRules: a search is run again only when it can answer otherwise", "[PathSearchRules]")
{
    REQUIRE_FALSE(LiquidSearchDiffers(false, true));
    REQUIRE(LiquidSearchDiffers(true, true));
    REQUIRE(LiquidSearchDiffers(false, false));     // it kept a part of an older corridor

    REQUIRE_FALSE(PlainSearchDiffers(false, false, false));
    REQUIRE_FALSE(PlainSearchDiffers(false, true, false));  // the start's whole island was seen
    REQUIRE(PlainSearchDiffers(false, true, true));
    REQUIRE(PlainSearchDiffers(true, false, false));
}

TEST_CASE("PathSearchRules: an older corridor is kept only between two ends that stand on it", "[PathSearchRules]")
{
    std::vector<int> const corridor = { 10, 11, 12, 13, 14 };
    auto const kept = [](std::vector<int> const& polys, int start, int end)
    {
        Kept const part = KeptCorridor(std::span<int const>(polys), start, end);
        return std::vector<int>(polys.begin() + part.First, polys.begin() + part.First + part.Count);
    };
    REQUIRE(kept(corridor, 10, 14) == corridor);
    REQUIRE(kept(corridor, 11, 13) == std::vector<int>{ 11, 12, 13 });
    REQUIRE(kept(corridor, 12, 12) == std::vector<int>{ 12 });
    // The chased unit left the corridor: nothing of it is kept, so no way leads over the place where it stood.
    REQUIRE(kept(corridor, 11, 20).empty());
    // It turned back behind the mover, or the mover is off the corridor.
    REQUIRE(kept(corridor, 13, 11).empty());
    REQUIRE(kept(corridor, 20, 13).empty());
    REQUIRE(kept({}, 10, 11).empty());
}

TEST_CASE("PathSearchRules: a body beside a floor's edge stands on it, over a liquid only on a floor above the surface", "[PathSearchRules]")
{
    // The deck stops at y -4851.3, the stairs' landing starts at y -4849.1, the ground between lies 7 yd lower under water.
    auto const floorAt = [](float /*x*/, float y) { return y < -4851.3f ? -54.0f : y > -4849.1f ? -54.15f : -61.02f; };
    float const water = -60.17f;
    CHECK(PathSearchRules::StandsOverCrack(4868.43f, -4849.22f, -54.14f, 0.6f, 1.5f, water, floorAt));
    CHECK_FALSE(PathSearchRules::StandsOverCrack(4868.43f, -4850.2f, -54.14f, 0.6f, 1.5f, water, floorAt));
    // A bot 1 yd over a shallow lake: the bed half a yard under the surface does not hold it.
    auto const bed = [](float, float) { return -0.5f; };
    CHECK_FALSE(PathSearchRules::StandsOverCrack(0.0f, 0.0f, 1.0f, 0.6f, 1.5f, 0.0f, bed));
    CHECK(PathSearchRules::StandsOverCrack(0.0f, 0.0f, 1.0f, 0.6f, 1.5f, -200000.0f, bed));
}

TEST_CASE("PathSearchRules: a crack between two floors is crossed on them, a drop's edge is not", "[PathSearchRules]")
{
    auto const over = [](float x, float y, auto&& floorAt) { return PathSearchRules::FloorAcrossCrack(x, y, 660.22f, 0.6f, 1.0f, floorAt); };
    // Two floor models meet along a slanted line; the slab under the joint is 4.5 yd lower.
    auto const crack = [](float x, float y)
    {
        float const off = (x - 4127.73f) * 0.495f + (y - 4483.2f) * 0.869f;
        return std::fabs(off) < 0.15f ? 655.49f : off < 0.0f ? 660.0f : 659.97f;
    };
    CHECK(over(4127.73f, 4483.2f, crack) == 660.0f);
    // The edge of a drop, a gap wider than the body, and a floor beside a hole that has none.
    CHECK(std::isnan(over(0.0f, 0.1f, [](float, float y) { return y < 0.0f ? 660.0f : 655.5f; })));
    CHECK(std::isnan(over(0.0f, 0.0f, [](float, float y) { return std::fabs(y) > 0.9f ? 660.0f : 655.5f; })));
    CHECK(std::isnan(over(0.0f, 0.1f, [](float, float y) { return y < 0.0f ? 660.0f : -200000.0f; })));
}
