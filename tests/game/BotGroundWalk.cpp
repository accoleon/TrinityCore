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

TEST_CASE("BotGroundWalk: a walker at the rim of ground finds the way round from there", "[bots][ground]")
{
    using BotGroundWalk::Disk;
    std::vector<Disk> const ground{ { 0.0f, 0.0f, 8.0f }, { 30.0f, 0.0f, 8.0f } };
    std::vector<Disk> const rim{ { 0.0f, 0.0f, 9.0f }, { 30.0f, 0.0f, 9.0f } };
    std::vector<Disk> const from = BotGroundWalk::FromWithinRim(rim, ground, -8.7f, 0.0f);
    REQUIRE(from[0].Radius < 8.7f);
    REQUIRE(from[0].Radius >= 8.0f);
    REQUIRE(from[1].Radius == 9.0f);
    REQUIRE(BotGroundWalk::InsideYards(-8.7f, 0.0f, -8.0f, 9.5f, rim) > 0.0f);
    REQUIRE(BotGroundWalk::InsideYards(-8.7f, 0.0f, -8.0f, 9.5f, from) <= 0.0f);
    REQUIRE(BotGroundWalk::InsideYards(-8.7f, 0.0f, 8.7f, 0.0f, from) > 0.0f);
    // In the ground itself nothing changes, nor from outside the rim.
    REQUIRE(BotGroundWalk::FromWithinRim(rim, ground, -5.0f, 0.0f)[0].Radius == 9.0f);
    REQUIRE(BotGroundWalk::FromWithinRim(rim, ground, -12.0f, 0.0f)[0].Radius == 9.0f);
}
