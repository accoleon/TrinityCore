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
#include "BotGroundWalk.h"
#include <cmath>
#include <random>

using namespace BotGroundWalk;

namespace
{
    /// Walks leg by leg, asking again after each yard and a half as a bot does, and returns the yards spent inside.
    float WalkInside(float x, float y, float toX, float toY, std::vector<Disk> const& disks, float& walked)
    {
        float inside = 0.0f;
        walked = 0.0f;
        for (int i = 0; i < 200 && std::hypot(toX - x, toY - y) > 0.01f; ++i)
        {
            Step const step = NextStep(x, y, toX, toY, disks);
            float const leg = std::hypot(step.X - x, step.Y - y);
            float const go = std::min(leg, 1.5f);
            float const nx = x + (step.X - x) / leg * go;
            float const ny = y + (step.Y - y) / leg * go;
            inside += InsideYards(x, y, nx, ny, disks);
            walked += go;
            x = nx;
            y = ny;
        }
        CHECK(std::hypot(toX - x, toY - y) <= 0.01f);
        return inside;
    }
}

TEST_CASE("Yards inside areas count an overlap once", "[BotGroundWalk]")
{
    CHECK(InsideYards(0, 0, 10, 0, {}) == 0.0f);
    CHECK(InsideYards(0, 0, 10, 0, { { 5, 0, 1 } }) == Catch::Approx(2.0f));
    CHECK(InsideYards(0, 0, 10, 0, { { 5, 0, 1 }, { 6, 0, 1 } }) == Catch::Approx(3.0f));
    CHECK(InsideYards(0, 0, 10, 0, { { 5, 1.5f, 1 } }) == 0.0f);
    CHECK(InsideYards(0, 0, 10, 0, { { 10, 0, 1 } }) == Catch::Approx(1.0f));
}

TEST_CASE("A clear walk goes straight to its end", "[BotGroundWalk]")
{
    Step const step = NextStep(0, 0, 20, 0, { { 10, 4, 1.6f } });
    CHECK_FALSE(step.Around);
    CHECK(step.X == 20.0f);
    CHECK(step.Y == 0.0f);
}

TEST_CASE("A spike in the way is walked round", "[BotGroundWalk]")
{
    std::vector<Disk> const disks{ { 10, 0, 1.6f } };
    Step const step = NextStep(0, 0, 20, 0, disks);
    CHECK(step.Around);
    CHECK(step.InsideYd < 0.1f);
    CHECK(step.WayYd < 22.0f);
    float walked = 0.0f;
    CHECK(WalkInside(0, 0, 20, 0, disks, walked) < 0.2f);
    CHECK(walked < 22.0f);
}

TEST_CASE("An end inside an area is reached", "[BotGroundWalk]")
{
    float walked = 0.0f;
    CHECK(WalkInside(0, 0, 10, 0, { { 10, 0, 1.6f } }, walked) == Catch::Approx(1.6f).margin(0.3f));
    CHECK(walked < 11.0f);
}

TEST_CASE("A wide area with no short way round is crossed", "[BotGroundWalk]")
{
    std::vector<Disk> wall;
    for (int i = -20; i <= 20; ++i)
        wall.push_back({ 10, float(i), 1.0f });
    Step const step = NextStep(0, 0, 20, 0, wall);
    CHECK(step.InsideYd == Catch::Approx(2.0f).margin(0.3f));
}

TEST_CASE("Through a field of spikes the way round saves most of the stings", "[BotGroundWalk]")
{
    // The Hoardmonger's cone: rings 5.5 yd apart, spikes 5.5 yd apart on them, each moved by up to 1.6 yd.
    std::mt19937 rng(5);
    std::uniform_real_distribution<float> jitter(-1.6f, 1.6f);
    std::uniform_real_distribution<float> bearing(-0.9f, 0.9f);
    float straight = 0.0f, routed = 0.0f, length = 0.0f, way = 0.0f;
    for (int field = 0; field < 40; ++field)
    {
        std::vector<Disk> disks;
        for (int ring = 0; ring < 6; ++ring)
        {
            float const r = 3.5f + 5.5f * ring;
            int const n = std::max(1, int(std::lround(2.0944f * r / 5.5f)));
            for (int i = 0; i < n; ++i)
            {
                float const d = r + jitter(rng), a = 1.0472f * (2.0f * (i + 0.5f) / n - 1.0f) + jitter(rng) / r;
                disks.push_back({ d * std::cos(a), d * std::sin(a), 1.6f });
            }
        }
        float const a = bearing(rng), x = 24.0f * std::cos(a), y = 24.0f * std::sin(a);
        float walked = 0.0f;
        straight += InsideYards(-3, 0, x, y, disks);
        routed += WalkInside(-3, 0, x, y, disks, walked);
        length += std::hypot(x + 3, y);
        way += walked;
    }
    CHECK(routed < 0.35f * straight);
    CHECK(way < 1.2f * length);
}

TEST_CASE("Before a knockback the stand is one whose flight starts and lands clear", "[BotGroundWalk]")
{
    Throw const knock{ 0, 0, 20 };

    SECTION("a clear flight keeps the spot")
    {
        CHECK(ThrowSpots(knock, 5, 0, 2, 8, { { 15, 0, 1.4f } }).empty());
        CHECK(ThrowSpots(knock, 5, 0, 2, 8, {}).empty());
    }
    SECTION("an area at the landing: a step to the side")
    {
        std::vector<Disk> const ground = { { 25, 0, 1.4f } };
        std::vector<ThrowSpot> const spots = ThrowSpots(knock, 5, 0, 2, 8, ground);
        REQUIRE(!spots.empty());
        CHECK(spots[0].LowYd == 0.0f);
        CHECK(std::hypot(spots[0].X - 5, spots[0].Y) < 3.5f);
    }
    SECTION("through fields of spikes")
    {
        std::mt19937 rng(9);
        std::uniform_real_distribution<float> jitter(-1.6f, 1.6f);
        std::uniform_real_distribution<float> bearing(-0.9f, 0.9f);
        int struck = 0, left = 0;
        for (int field = 0; field < 200; ++field)
        {
            std::vector<Disk> disks;
            for (int ring = 0; ring < 6; ++ring)
            {
                float const r = 3.5f + 5.5f * ring;
                int const n = std::max(1, int(std::lround(2.0944f * r / 5.5f)));
                for (int i = 0; i < n; ++i)
                {
                    float const d = r + jitter(rng), a = 1.0472f * (2.0f * (i + 0.5f) / n - 1.0f) + jitter(rng) / r;
                    disks.push_back({ d * std::cos(a), d * std::sin(a), 1.4f });
                }
            }
            float const a = bearing(rng), x = 6.0f * std::cos(a), y = 6.0f * std::sin(a);
            if (ThrowLowYards(knock, x, y, disks) <= 0.0f)
                continue;
            ++struck;
            std::vector<ThrowSpot> const spots = ThrowSpots(knock, x, y, 2, 8, disks);
            if (spots.empty() || spots[0].LowYd > 0.0f)
                ++left;
        }
        CHECK(struck > 40);
        CHECK(left * 10 < struck);
    }
}

TEST_CASE("A walk round areas grown by the escape's margin never starts an escape", "[BotGroundWalk]")
{
    // Two pools of 4 yards beside each other on the straight line: the way leads round both, and no point of it lies
    // within a yard of an edge, where a member's escape would start.
    std::vector<Disk> const pools = { { 10.0f, 1.0f, 4.0f }, { 14.0f, -4.0f, 4.0f } };
    std::vector<Disk> grown = pools;
    for (Disk& disk : grown)
        disk.Radius += 1.25f;
    float x = 0.0f, y = 0.0f;
    for (int leg = 0; leg < 40 && std::hypot(30.0f - x, y) > 0.1f; ++leg)
    {
        Step const step = NextStep(x, y, 30.0f, 0.0f, grown);
        for (int i = 0; i <= 20; ++i)
            for (Disk const& pool : pools)
                CHECK(std::hypot(x + (step.X - x) * i / 20.0f - pool.X, y + (step.Y - y) * i / 20.0f - pool.Y) > pool.Radius + 1.0f);
        x = step.X;
        y = step.Y;
    }
    CHECK(std::hypot(30.0f - x, y) <= 0.1f);
}

TEST_CASE("A walk round an area keeps off its edge when there is room", "[BotGroundWalk]")
{
    std::vector<Disk> const area = { { 10, 0, 4 } };
    // Past the edge itself the line is clear; at a distance from it the walk turns.
    CHECK_FALSE(NextStep(0, 4.5f, 20, 4.5f, area).Around);
    Step const step = WalkRound(0, 4.5f, 20, 4.5f, area, { 1.25f, 0.25f });
    CHECK(step.Around);
    CHECK(InsideYards(0, 4.5f, step.X, step.Y, { { 10, 0, 5.2f } }) == 0.0f);
    CHECK_FALSE(WalkRound(0, 6, 20, 6, area, { 1.25f, 0.25f }).Around);
}

TEST_CASE("A walk between two close areas takes the narrow way when the wide one is shut", "[BotGroundWalk]")
{
    // The gap of 2 yd is the only opening of a long row of areas.
    std::vector<Disk> row;
    for (int i = 0; i < 12; ++i)
    {
        row.push_back({ 10, 5.0f + 6.0f * float(i), 4 });
        row.push_back({ 10, -5.0f - 6.0f * float(i), 4 });
    }
    CHECK(InsideYards(0, 0, 20, 0, row) == 0.0f);
    Step const step = WalkRound(0, 2, 20, 0, row, { 1.25f, 0.25f });
    CHECK(step.InsideYd < 0.5f);
}

TEST_CASE("A walk longer than the search is planned to a point on it", "[BotGroundWalk]")
{
    std::vector<Disk> const area = { { 12, 0, 4 } };
    CHECK_FALSE(NextStep(0, 0, 69, 0, area).Around);
    Step const step = WalkRound(0, 0, 69, 0, area, { 1.25f });
    CHECK(step.Around);
    CHECK(step.InsideYd < 0.01f);
}

TEST_CASE("A thrown melee dealer asks for a way back to its victim, not on to the landing", "[BotGroundWalk]")
{
    CHECK(AskInFlight(false, true, true, false) == FlightAsk::Walk);
    CHECK(AskInFlight(true, true, true, false) == FlightAsk::Return);
    CHECK(AskInFlight(true, true, true, true) == FlightAsk::Nothing);     // it leaves an area, or its circle is behind it
    CHECK(AskInFlight(true, true, false, false) == FlightAsk::Nothing);
    CHECK(AskInFlight(true, false, true, false) == FlightAsk::Nothing);
}

TEST_CASE("A walked path meets the first ground on it and leaves it behind", "[BotGroundWalk]")
{
    std::vector<Disk> const pool{ { 10.0f, 0.0f, 3.0f } };
    // straight through the pool: met at its edge, left a clearance past the far one
    PathMeets const straight = FirstGround({ { 0.0f, 0.0f }, { 30.0f, 0.0f } }, pool, 20.0f, 0.5f);
    CHECK(straight.Meets);
    CHECK(straight.MeetsYd == Catch::Approx(7.0f).margin(0.5f));
    CHECK(straight.HasExit);
    CHECK(straight.X >= 13.5f);
    CHECK(straight.X <= 14.1f);
    // a path that bends before the pool does not meet it, though its end lies behind it
    CHECK_FALSE(FirstGround({ { 0.0f, 0.0f }, { 4.0f, 6.0f }, { 16.0f, 6.0f }, { 20.0f, 0.0f } }, pool, 30.0f, 0.5f).Meets);
    // ground past the look-ahead is a later leg's
    CHECK_FALSE(FirstGround({ { -20.0f, 0.0f }, { 30.0f, 0.0f } }, pool, 20.0f, 0.5f).Meets);
    // an end inside the pool has no exit
    PathMeets const covered = FirstGround({ { 0.0f, 0.0f }, { 10.0f, 1.0f } }, pool, 20.0f, 0.5f);
    CHECK(covered.Meets);
    CHECK_FALSE(covered.HasExit);
    CHECK_FALSE(FirstGround({ { 0.0f, 0.0f } }, pool, 20.0f, 0.5f).Meets);
}

TEST_CASE("A walk at ground goes round it, waits at its rim or crosses it once", "[BotGroundWalk]")
{
    CHECK(AtGround(true, 0, 5000, true) == GroundLeg::Round);
    CHECK(AtGround(true, 9000, 5000, true) == GroundLeg::Round);
    CHECK(AtGround(false, 0, 5000, true) == GroundLeg::Hold);
    CHECK(AtGround(false, 5000, 5000, true) == GroundLeg::Cross);
    // an end inside the ground is waited for
    CHECK(AtGround(false, 5000, 5000, false) == GroundLeg::Hold);
    // Ground 9 yd wide is as crossable from 18 yd off as from its rim.
    CHECK(CrossYards(18.2f, 26.8f) < 9.0f);
    CHECK(CrossYards(0.0f, 26.8f) > 20.0f);
    CHECK(CrossYards(0.4f, 0.0f) == 0.0f);
}

TEST_CASE("A walk led back into a pool it was turned out of goes round it leg by leg", "[BotGroundWalk]")
{
    // A pool beside the way to a far use point: the walker stands at its rim, the straight way on leads through it.
    std::vector<Disk> const pool{ { 4322.5f, -5161.5f, 4.0f } };
    std::vector<Disk> const rim{ { 4322.5f, -5161.5f, 5.0f } };
    float x = 4327.5f, y = -5158.0f;
    float const toX = 4260.7f, toY = -5219.5f;
    PathMeets const meets = FirstGround({ { x, y }, { toX, toY } }, rim, 20.0f, 0.25f);
    CHECK(meets.Meets);
    CHECK(meets.HasExit);
    for (int i = 0; i < 40 && std::hypot(meets.X - x, meets.Y - y) > 0.5f; ++i)
    {
        Step const leg = WalkRound(x, y, meets.X, meets.Y, pool, { 1.25f });
        CHECK(InsideYards(x, y, leg.X, leg.Y, rim) == Catch::Approx(0.0f).margin(0.05f));
        float const yd = std::hypot(leg.X - x, leg.Y - y);
        float const go = std::min(yd, 1.5f);
        x += (leg.X - x) / yd * go;
        y += (leg.Y - y) / yd * go;
    }
    CHECK(std::hypot(meets.X - x, meets.Y - y) <= 0.5f);
}

TEST_CASE("A way round an area keeps to the circle it is bound to", "[BotGroundWalk]")
{
    // What strikes at a touch lies near the edge of the circle (8.5 yd of it walked in): the shorter way round it is outside.
    std::vector<Disk> const touch{ { 0.0f, -6.0f, 3.2f } };
    auto const farthest = [&](Config const& config, float x, float y, float& inside)
    {
        constexpr float ToX = -4.0f, ToY = -6.9f;
        float far = 0.0f;
        inside = 0.0f;
        for (int i = 0; i < 200 && std::hypot(ToX - x, ToY - y) > 0.01f; ++i)
        {
            Step const step = NextStep(x, y, ToX, ToY, touch, config);
            float const leg = std::hypot(step.X - x, step.Y - y);
            float const go = std::min(leg, 1.5f);
            float const nx = x + (step.X - x) / leg * go;
            float const ny = y + (step.Y - y) / leg * go;
            inside += InsideYards(x, y, nx, ny, touch);
            x = nx;
            y = ny;
            far = std::max(far, std::hypot(x, y));
        }
        CHECK(std::hypot(ToX - x, ToY - y) <= 0.01f);
        return far;
    };
    float inside = 0.0f;
    CHECK(farthest({}, 4.0f, -6.9f, inside) > 9.0f);
    Config bound;
    bound.Bound = { 0.0f, 0.0f, 8.5f };
    CHECK(farthest(bound, 4.0f, -6.9f, inside) <= 8.5f);
    CHECK(inside < 0.5f);
    // Thrown out of the circle it comes back in at once and goes round inside.
    CHECK(NextStep(6.8f, -11.7f, -4.0f, -6.9f, touch, bound).Around);
    CHECK(farthest(bound, 6.8f, -11.7f, inside) <= 13.6f);
    CHECK(inside < 0.5f);
    Step const back = NextStep(6.8f, -11.7f, -4.0f, -6.9f, touch, bound);
    CHECK(std::hypot(back.X, back.Y) <= 8.6f);
}

TEST_CASE("A way round areas at the rim of a boss fight's floor stays on the floor", "[BotGroundWalk]")
{
    // The walker stands at the rim of a floor of 29 yd, its victim across it; three areas shut the way in but for a gap.
    std::vector<Disk> const ground{ { 20.0f, 0.0f, 5.0f }, { 20.0f, 10.5f, 5.0f }, { 20.0f, -13.0f, 5.0f } };
    Step const free = NextStep(28.5f, 0.0f, -4.0f, 0.0f, ground);
    Config floor;
    floor.Bound = { 0.0f, 0.0f, 29.0f - FLOOR_RIM_YD };
    floor.OutsideCostYd = OFF_FLOOR_COST_YD;
    float x = 28.5f, y = 0.0f, farthest = 0.0f;
    for (int32 i = 0; i < 12 && std::hypot(x + 4.0f, y) > 1.0f; ++i)
    {
        Step const step = NextStep(x, y, -4.0f, 0.0f, ground, floor);
        CHECK(step.InsideYd <= free.StraightInsideYd);
        x = step.X;
        y = step.Y;
        farthest = std::max(farthest, std::hypot(x, y));
    }
    CHECK(std::hypot(x + 4.0f, y) <= 1.0f);
    CHECK(farthest <= 29.0f);
}

TEST_CASE("Off a boss fight's floor no way round is cheaper than one through the areas on it", "[BotGroundWalk]")
{
    // A wall of areas from rim to rim: the way round leads past the rim.
    std::vector<Disk> ground;
    for (float y = -24.0f; y <= 24.0f; y += 6.0f)
        ground.push_back({ 18.0f, y, 4.0f });
    Config wide;
    wide.MarginYd = 30.0f;
    Step const past = NextStep(27.0f, 0.0f, 0.0f, 0.0f, ground, wide);
    Config floor = wide;
    floor.Bound = { 0.0f, 0.0f, 28.0f };
    floor.OutsideCostYd = OFF_FLOOR_COST_YD;
    Step const on = NextStep(27.0f, 0.0f, 0.0f, 0.0f, ground, floor);
    CHECK(past.InsideYd == 0.0f);
    CHECK(on.InsideYd > 0.0f);
    CHECK(on.WayYd < past.WayYd);
}

TEST_CASE("The way to a leg's end that bends into the ground is no way round it", "[BotGroundWalk]")
{
    std::vector<Disk> const pool{ { 4324.0f, -5027.7f, 3.75f } };
    // The straight line to the leg's end keeps out; the walked one turns at a boulder's corner beside the pool.
    CHECK(InsideYards(4329.0f, -5027.7f, 4328.5f, -5034.0f, pool) == 0.0f);
    CHECK_FALSE(PathClear({ { 4329.0f, -5027.7f }, { 4327.7f, -5027.7f }, { 4322.9f, -5034.8f } }, pool));
    CHECK(PathClear({ { 4329.0f, -5027.7f }, { 4329.0f, -5022.0f }, { 4320.0f, -5022.0f } }, pool));
    CHECK(PathClear({ { 4329.0f, -5027.7f } }, pool));
    CHECK(PathClear({ { 4329.0f, -5027.7f }, { 4322.9f, -5034.8f } }, {}));
}

TEST_CASE("A walk with no way through lasting ground gives the feet back after its wait", "[BotGroundWalk]")
{
    CHECK_FALSE(GivesUp(GroundLeg::Hold, 0, 1500));
    CHECK_FALSE(GivesUp(GroundLeg::Hold, 1499, 1500));
    CHECK(GivesUp(GroundLeg::Hold, 1500, 1500));
    // Ground that ends within reach is crossed at that moment, not given up at.
    CHECK_FALSE(GivesUp(AtGround(false, 1500, 1500, true), 1500, 1500));
    CHECK(GivesUp(AtGround(false, 1500, 1500, false), 1500, 1500));
    CHECK_FALSE(GivesUp(GroundLeg::Round, 9000, 1500));
}

TEST_CASE("Only a short way round the ground is planned on the straight line", "[BotGroundWalk]")
{
    CHECK(PlansStraight(8.0f));
    CHECK(PlansStraight(LOOK_YD));
    CHECK_FALSE(PlansStraight(78.4f));
    // A long walk is planned to a point on the straight line, which the walked path round a ledge never passes.
    std::vector<Disk> const pools{ { 0.0f, -20.0f, 6.0f }, { 3.0f, -30.0f, 6.0f } };
    std::vector<std::pair<float, float>> const ledge{ { 0.0f, 0.0f }, { 30.0f, -5.0f }, { 30.0f, -70.0f }, { 0.0f, -80.0f } };
    CHECK(WalkRound(0.0f, 0.0f, 0.0f, -80.0f, pools, { 1.0f }).Around);
    CHECK_FALSE(FirstGround(ledge, pools, LOOK_YD, 1.0f).Meets);
}

TEST_CASE("A leg back to where an earlier leg began is no way round", "[BotGroundWalk]")
{
    std::vector<std::pair<float, float>> const starts{ { 4239.4f, -5212.6f } };
    CHECK_FALSE(LeadsBack({}, 4239.4f, -5212.6f));
    CHECK_FALSE(LeadsBack(starts, 4238.4f, -5209.6f));
    CHECK(LeadsBack(starts, 4239.0f, -5212.0f));
    // With no way round it waits, and then crosses ground that ends within reach.
    CHECK(AtGround(false, 0, 5000, true) == GroundLeg::Hold);
    CHECK(AtGround(false, 5000, 5000, true) == GroundLeg::Cross);
}

TEST_CASE("Among creatures that stand side by side the whole way is weighed, not the first one's rim", "[BotGroundWalk]")
{
    // Nine still creatures round the ward the party has to stand behind, their reach on the walker's centre.
    constexpr float Reach = 3.42f;
    std::vector<Disk> disks;
    for (auto const& [x, y] : { std::pair{ 4990.0f, -4851.6f }, { 5000.1f, -4853.6f }, { 4982.3f, -4860.3f }, { 4984.6f, -4845.0f }, { 5011.5f, -4846.0f },
        { 5000.2f, -4820.5f }, { 4974.1f, -4863.6f }, { 4986.4f, -4836.2f }, { 4991.5f, -4860.4f } })
        disks.push_back({ x, y, Reach });
    float const toX = 4982.24f, toY = -4851.72f;

    auto const arrivesIn = [&](float x, float y)
    {
        float walked = 0.0f;
        for (int i = 0; i < 40; ++i)
        {
            float const leftYd = std::hypot(toX - x, toY - y);
            if (leftYd < 0.5f)
                return walked;
            std::optional<Step> const step = ClearWay(x, y, toX, toY, disks, { 1.0f, 0.25f });
            if (!step)
                return -1.0f;
            float const leg = std::hypot(step->X - x, step->Y - y);
            REQUIRE((leg >= LEG_LEAST_YD || leftYd < LEG_LEAST_YD + 0.01f));
            // The move is given again every 400 ms at a run.
            float const go = std::min(leg, 2.8f);
            float const nx = x + (step->X - x) / leg * go;
            float const ny = y + (step->Y - y) / leg * go;
            CHECK(InsideYards(x, y, nx, ny, disks) <= 0.0f);
            walked += go;
            x = nx;
            y = ny;
        }
        return -2.0f;
    };
    for (auto const& [x, y] : { std::pair{ 4997.0f, -4843.5f }, { 4998.1f, -4847.0f }, { 4995.1f, -4853.3f }, { 4992.8f, -4846.8f }, { 4990.0f, -4846.0f } })
    {
        CAPTURE(x, y);
        float const yards = arrivesIn(x, y);
        CHECK(yards > 0.0f);
        CHECK(yards < 26.0f);
    }

    SECTION("with every gap closed there is no clear way")
    {
        for (Disk& disk : disks)
            disk.Radius = 5.5f;
        CHECK_FALSE(ClearWay(4997.0f, -4846.5f, toX, toY, disks, { 1.0f, 0.0f }).has_value());
    }
    SECTION("nothing on the line: straight on")
    {
        std::optional<Step> const step = ClearWay(4997.0f, -4870.0f, 4980.0f, -4880.0f, disks, { 1.0f });
        REQUIRE(step.has_value());
        CHECK_FALSE(step->Around);
        CHECK(step->X == 4980.0f);
    }
}

TEST_CASE("BotGroundWalk: the way round lasting ground keeps out of the reach of a creature that stands beside it", "[bots][ground]")
{
    // A pool on the line to the target, a waiting creature west of it: round the pool on the west side leads into its reach.
    std::vector<Disk> disks{ { 1.0f, 8.0f, 3.0f } };
    Step const without = WalkRound(0.0f, 0.0f, 0.0f, 16.0f, disks, { 1.25f, 0.5f });
    REQUIRE(without.Around);
    CHECK(without.X < 0.0f);
    Disk const reach{ -21.0f, 8.0f, 19.0f };
    REQUIRE(KeepsOut(reach, 0.0f, 0.0f, 0.0f, 16.0f));
    disks.push_back(reach);
    Step const with = WalkRound(0.0f, 0.0f, 0.0f, 16.0f, disks, { 1.25f, 0.5f });
    REQUIRE(with.Around);
    CHECK(with.X > 0.0f);

    CHECK_FALSE(KeepsOut(reach, -5.0f, 8.0f, 0.0f, 16.0f));     // the walk begins in the reach
    CHECK_FALSE(KeepsOut(reach, 0.0f, 0.0f, -5.0f, 8.0f));      // the target stands in it
    CHECK_FALSE(KeepsOut({ -60.0f, 8.0f, 19.0f }, 0.0f, 0.0f, 0.0f, 16.0f));
}

TEST_CASE("BotGroundWalk: a walk whose end lies in lasting ground ends beside it", "[bots][groundwalk]")
{
    std::vector<Disk> const disks{ { 0.0f, 0.0f, 4.0f }, { 5.0f, 0.0f, 4.0f } };
    // A dry end is kept.
    auto const kept = DryPlace(20.0f, 0.0f, -10.0f, 0.0f, disks, 12.0f);
    REQUIRE(kept.has_value());
    CHECK(kept->first == 20.0f);
    // In the ground: the nearest dry place, on the walker's side.
    auto const aside = DryPlace(0.0f, 0.0f, -10.0f, 0.0f, disks, 12.0f);
    REQUIRE(aside.has_value());
    CHECK_FALSE(Covered(aside->first, aside->second, disks));
    CHECK(aside->first < -4.0f);
    CHECK(std::hypot(aside->first, aside->second) <= 5.5f);
    // Nothing dry within reach.
    CHECK_FALSE(DryPlace(0.0f, 0.0f, -10.0f, 0.0f, { { 0.0f, 0.0f, 30.0f } }, 12.0f).has_value());
}

TEST_CASE("A knockback carries farther past a ledge than over level ground", "[BotGroundWalk]")
{
    constexpr float Gravity = 19.29f;
    float const level = FlightYd(20.0f, 10.0f, Gravity, [](float) { return 0.0f; });
    // 2 * 10 / 19.29 s of flight
    CHECK(level >= 20.5f);
    CHECK(level <= 21.0f);
    // an 11 yd drop five yards from the start
    float const ledge = FlightYd(20.0f, 10.0f, Gravity, [](float yd) { return yd < 5.0f ? 0.0f : -11.0f; });
    CHECK(ledge >= 33.0f);
    CHECK(ledge <= 37.0f);
    // a wall, and a knock without speed
    CHECK(FlightYd(20.0f, 10.0f, Gravity, [](float yd) { return yd < 9.0f ? 0.0f : 30.0f; }) <= 10.0f);
    CHECK(FlightYd(0.0f, 10.0f, Gravity, [](float) { return 0.0f; }) == 0.0f);
}

TEST_CASE("Ground walk: a member in reach walks through no touch for a better place", "[botgroundwalk]")
{
    using BotGroundWalk::KeepsPlace;
    CHECK(KeepsPlace(true, false, 12.2f));
    CHECK_FALSE(KeepsPlace(true, false, 0.0f));
    // Out of reach it has to go, and a tank's place is the fight's.
    CHECK_FALSE(KeepsPlace(false, false, 12.2f));
    CHECK_FALSE(KeepsPlace(true, true, 12.2f));
}

TEST_CASE("BotGroundWalk::ClearWay leads a tank out of a corner closed by areas about to land", "[BotGroundWalk]")
{
    std::vector<Disk> const disks = { { 4605.0f, -5190.1f, 5.5f }, { 4600.4f, -5195.6f, 5.5f }, { 4601.0f, -5194.0f, 5.5f }, { 4594.0f, -5205.0f, 5.5f } };
    Config floor;
    floor.Bound = { 4587.5f, -5209.5f, 29.0f };
    floor.OutsideCostYd = OFF_FLOOR_COST_YD;
    float const toX = 4566.0f, toY = -5182.5f;
    float x = 4607.4f, y = -5198.8f;
    float walked = 0.0f;
    for (int i = 0; i < 60 && std::hypot(toX - x, toY - y) >= 0.5f; ++i)
    {
        std::optional<Step> const step = ClearWay(x, y, toX, toY, disks, { 1.25f, 0.5f }, TankWay(floor));
        REQUIRE(step.has_value());
        float const leg = std::hypot(step->X - x, step->Y - y);
        float const go = std::min(leg, 2.8f);
        float const nx = x + (step->X - x) / leg * go;
        float const ny = y + (step->Y - y) / leg * go;
        CHECK(InsideYards(x, y, nx, ny, disks) <= 0.0f);
        walked += go;
        x = nx;
        y = ny;
    }
    CHECK(std::hypot(toX - x, toY - y) < 0.5f);
    CHECK(walked < 75.0f);
}

TEST_CASE("BotGroundWalk: a waypoint in lasting ground is passed beside it", "[bots][groundwalk]")
{
    REQUIRE(PassesBeside(true, 2.0f, 3.0f));
    REQUIRE_FALSE(PassesBeside(true, 5.0f, 3.0f));
    // A dry waypoint is reached itself.
    REQUIRE_FALSE(PassesBeside(false, 0.0f, 3.0f));
}

TEST_CASE("Ground walk: between creatures that strike at a touch a way leads through the gaps their escape edges close", "[botgroundwalk]")
{
    // Reach 3 yd, the escape starts 1 yd off it, a way may pass 0.4 yd off it.
    std::vector<Disk> const touches = { { 5001.9f, -4826.5f, 4.0f, 0.6f }, { 5011.7f, -4828.3f, 4.0f, 0.6f }, { 5014.7f, -4820.5f, 4.0f, 0.6f },
        { 5017.8f, -4834.5f, 4.0f, 0.6f }, { 5008.8f, -4836.9f, 4.0f, 0.6f }, { 5020.9f, -4826.6f, 4.0f, 0.6f } };
    std::vector<Disk> reach = touches;
    for (Disk& disk : reach)
        disk.Radius = 3.3f;
    Config floor;
    floor.Bound = { 4990.0f, -4850.0f, 34.0f };
    floor.OutsideCostYd = OFF_FLOOR_COST_YD;
    float const toX = 4998.0f, toY = -4846.0f;
    float x = 5017.3f, y = -4830.4f;
    REQUIRE_FALSE(Covered(x, y, reach));
    std::vector<Disk> solid = touches;
    for (Disk& disk : solid)
        disk.Slack = 0.0f;
    CHECK_FALSE(ClearWay(x, y, toX, toY, solid, { 1.25f, 0.5f }, floor).has_value());
    for (int i = 0; i < 80 && std::hypot(toX - x, toY - y) >= 0.5f; ++i)
    {
        std::optional<Step> const step = ClearWay(x, y, toX, toY, touches, { 1.25f, 0.5f }, floor);
        REQUIRE(step.has_value());
        float const leg = std::hypot(step->X - x, step->Y - y);
        float const go = std::min(leg, 2.0f);
        float const nx = x + (step->X - x) / leg * go;
        float const ny = y + (step->Y - y) / leg * go;
        CHECK(InsideYards(x, y, nx, ny, reach) <= 0.0f);
        x = nx;
        y = ny;
    }
    CHECK(std::hypot(toX - x, toY - y) < 0.5f);
}

TEST_CASE("Ground walk: an area without slack is never passed nearer than its margin", "[botgroundwalk]")
{
    std::vector<Disk> const mixed = { { 0.0f, 4.2f, 4.0f }, { 0.0f, -4.2f, 4.0f, 0.6f } };
    std::vector<Disk> const seen = WithoutSlack(mixed, 0.5f);
    CHECK(seen[0].Radius == 4.5f);
    CHECK(std::fabs(seen[1].Radius - 3.4f) < 0.001f);
    CHECK(HasSlack(mixed));
    CHECK_FALSE(HasSlack(seen));
}

TEST_CASE("Ground walk: a walk beside a touch goes on, one into it or that ends at its edge does not", "[botgroundwalk]")
{
    Disk const touch{ 0.0f, 0.0f, 4.0f, 0.6f };
    CHECK(PassesBesideTouch({ { -8.0f, 3.6f }, { 8.0f, 3.6f } }, touch));
    CHECK_FALSE(PassesBesideTouch({ { -8.0f, 3.0f }, { 8.0f, 3.0f } }, touch));
    CHECK_FALSE(PassesBesideTouch({ { -8.0f, 3.6f }, { 0.0f, 3.6f } }, touch));
    CHECK_FALSE(PassesBesideTouch({ { 2.0f, 0.0f }, { 8.0f, 0.0f } }, touch));
    CHECK_FALSE(PassesBesideTouch({ { -8.0f, 3.6f } }, touch));
}
