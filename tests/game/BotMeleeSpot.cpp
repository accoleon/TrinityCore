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

#include "BotMeleeSpot.h"

using namespace BotMeleeSpot;

namespace
{
    constexpr float PI = 3.14159265f;
    // The target faces the tank along +x, with the pack round the tank.
    Ring const BOSS{ { 0.0f, 0.0f }, 0.0f, 6.0f };
    std::vector<Point> const PACK{ { 0.0f, 0.0f }, { 7.0f, 1.0f }, { 7.0f, -1.0f }, { 6.0f, 0.0f }, { 8.0f, 0.0f } };
    bool Anywhere(float) { return true; }
    float OffFront(float angle) { return std::fabs(std::remainder(angle, 2.0f * PI)); }
}

TEST_CASE("Melee spot: beside the target when the pack stands before it", "[bots][meleespot]")
{
    REQUIRE(Struck(BOSS, PI, PACK) == 1);
    std::optional<float> const angle = PackAngle(BOSS, PACK, PI, std::nullopt, PI * 0.9f, Anywhere);
    REQUIRE(angle);
    CHECK(Struck(BOSS, *angle, PACK) == 5);
    CHECK(OffFront(*angle) >= OFF_FRONT_RAD - 0.01f);
    CHECK(*angle < PI);         // the side the member is on
}

TEST_CASE("Melee spot: behind the target when that reaches the pack or there is none", "[bots][meleespot]")
{
    CHECK_FALSE(PackAngle(BOSS, { { 0.0f, 0.0f } }, PI, std::nullopt, PI, Anywhere));
    CHECK_FALSE(PackAngle(BOSS, { { 0.0f, 0.0f }, { -3.0f, 1.0f }, { 2.0f, 2.0f } }, PI, std::nullopt, PI, Anywhere));
    CHECK_FALSE(PackAngle(BOSS, { { 0.0f, 0.0f }, { 8.0f, 0.0f } }, PI, std::nullopt, PI, Anywhere));      // one creature more is no walk
}

TEST_CASE("Melee spot: a spot turned to is kept while no other reaches clearly more", "[bots][meleespot]")
{
    float const side = PI / 3.0f;
    CHECK(PackAngle(BOSS, PACK, PI, side, side, Anywhere) == side);
    CHECK_FALSE(PackAngle(BOSS, { { 0.0f, 0.0f } }, PI, side, side, Anywhere));
}

TEST_CASE("Melee spot: only where the member can stand", "[bots][meleespot]")
{
    std::optional<float> const angle = PackAngle(BOSS, PACK, PI, std::nullopt, PI * 0.9f, [](float at) { return at > PI; });
    REQUIRE(angle);
    CHECK(*angle > PI);
    CHECK_FALSE(PackAngle(BOSS, PACK, PI, std::nullopt, PI, [](float) { return false; }));
}
