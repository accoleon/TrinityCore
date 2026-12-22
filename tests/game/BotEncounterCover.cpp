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
#include "BotEncounter.h"
#include "BotEncounterCover.h"
#include <cmath>

namespace
{
    // The covering creature at the origin, the caster 10 yd west of it: "behind" is east (bearing 0).
    constexpr float CoverX = 0.0f;
    constexpr float CoverY = 0.0f;
    constexpr float CasterX = -10.0f;
    constexpr float CasterY = 0.0f;
    float const Arc35 = 35.0f * float(M_PI) / 180.0f;
    float const Arc60 = 60.0f * float(M_PI) / 180.0f;

    // The script's own test of a barrier (a 60 degree half arc, 20 yd from the cover).
    bool BehindBarrier(float x, float y)
    {
        return BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, x, y, 0.0f, 20.0f, Arc60);
    }
}

TEST_CASE("BotEncounter cover: one member stands on the line away from the caster", "[bots][encounter][cover]")
{
    float x = 0.0f, y = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 2.0f, 0.0f, 0, 1, x, y);
    REQUIRE(x == Catch::Approx(2.0f).margin(1e-4));
    REQUIRE(y == Catch::Approx(0.0f).margin(1e-4));
}

TEST_CASE("BotEncounter cover: the members spread evenly over the arc, every spot behind the barrier", "[bots][encounter][cover]")
{
    uint32 const count = 4;
    float firstY = 0.0f, lastY = 0.0f;
    for (uint32 i = 0; i < count; ++i)
    {
        float x = 0.0f, y = 0.0f;
        BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, i, count, x, y);
        REQUIRE(std::hypot(x, y) == Catch::Approx(7.0f).margin(1e-3));
        REQUIRE(x > 0.0f);
        REQUIRE(BehindBarrier(x, y));
        REQUIRE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, x, y, 1.0f, 10.0f, Arc35 + 1e-3f));
        if (i == 0)
            firstY = y;
        lastY = y;
    }
    // The outer slots sit on the arc's two edges, one each side of the line.
    REQUIRE(firstY == Catch::Approx(-7.0f * std::sin(Arc35)).margin(1e-3));
    REQUIRE(lastY == Catch::Approx(7.0f * std::sin(Arc35)).margin(1e-3));
}

TEST_CASE("BotEncounter cover: the spots turn with the caster", "[bots][encounter][cover]")
{
    // The caster north of the cover: behind is south.
    float x = 0.0f, y = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, 0.0f, 12.0f, 5.0f, Arc35, 0, 1, x, y);
    REQUIRE(x == Catch::Approx(0.0f).margin(1e-4));
    REQUIRE(y == Catch::Approx(-5.0f).margin(1e-4));
    // A slot index past the count stands on the last slot.
    float lx = 0.0f, ly = 0.0f, ox = 0.0f, oy = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, 2, 3, lx, ly);
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, 9, 3, ox, oy);
    REQUIRE(ox == Catch::Approx(lx).margin(1e-4));
    REQUIRE(oy == Catch::Approx(ly).margin(1e-4));
}

TEST_CASE("BotEncounter cover: in front of the cover, beside it or too far is not in cover", "[bots][encounter][cover]")
{
    // Between the caster and the cover (where the tank stood before the barrier).
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, -4.0f, 0.0f, 1.0f, 10.0f, Arc35));
    REQUIRE_FALSE(BehindBarrier(-4.0f, 0.0f));
    // Square beside it.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 0.0f, 6.0f, 1.0f, 10.0f, Arc35));
    // Behind, past the stand slack.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 12.0f, 0.0f, 1.0f, 10.0f, Arc35));
    // On top of the cover.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 0.5f, 0.0f, 1.0f, 10.0f, Arc35));
    // Across the bearing's wrap (the caster east, behind is west at +-180 degrees).
    REQUIRE(BotEncounter::InCover(CoverX, CoverY, 10.0f, 0.0f, -6.0f, 0.5f, 1.0f, 10.0f, Arc35));
    REQUIRE(BotEncounter::InCover(CoverX, CoverY, 10.0f, 0.0f, -6.0f, -0.5f, 1.0f, 10.0f, Arc35));
}

TEST_CASE("BotEncounter cover: an announced cast opens the window within the lead time and holds through the cast", "[bots][encounter][cover]")
{
    REQUIRE(BotEncounter::CoverWindowOpens(2500, 3000));
    REQUIRE(BotEncounter::CoverWindowOpens(3000, 3000));
    REQUIRE_FALSE(BotEncounter::CoverWindowOpens(3001, 3000));
    // Announced 3 s ahead of a 7 s cast: open for 3 + 7 + 1.5 s.
    uint32 const end = BotEncounter::CoverWindowEnd(10000, 3000, 7000, 1500);
    REQUIRE(end == 21500);
    REQUIRE(BotEncounter::CoverWindowHolds(10000, end));
    REQUIRE(BotEncounter::CoverWindowHolds(20999, end));
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(21500, end));
    // No window recorded.
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(5000, 0));
    // Across the clock's wrap.
    uint32 const wrapEnd = BotEncounter::CoverWindowEnd(0xFFFFF000u, 3000, 7000, 1500);
    REQUIRE(BotEncounter::CoverWindowHolds(0xFFFFF000u, wrapEnd));
    REQUIRE(BotEncounter::CoverWindowHolds(2000, wrapEnd));
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(9000, wrapEnd));
}

TEST_CASE("BotEncounter::AddArenaLimit lets a member reach an add at the arena's rim", "[BotEncounterCover]")
{
    using BotEncounter::AddArenaLimit;
    CHECK(AddArenaLimit(29.0f, 10.0f, 1.5f, 1.5f) == 29.0f);                    // well inside
    CHECK(AddArenaLimit(29.0f, 28.0f, 1.5f, 1.5f) == Catch::Approx(33.0f));     // round an add inside the rim
    CHECK(AddArenaLimit(29.0f, 28.0f, 6.0f, 1.5f) == Catch::Approx(35.0f));     // ... at most 6 yd past the rim
    CHECK(AddArenaLimit(29.0f, 36.0f, 1.5f, 1.5f) == Catch::Approx(34.5f));     // the near side of one past the rim
    CHECK(AddArenaLimit(29.0f, 29.5f, 1.5f, 1.5f) == 29.0f);
    CHECK(AddArenaLimit(29.0f, 40.0f, 1.5f, 1.5f) == 29.0f);                    // too far out to follow
}
