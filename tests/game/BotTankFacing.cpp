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
#include "BotTankFacing.h"
#include <cmath>

namespace
{
    constexpr float Deg = 3.14159265358979323846f / 180.0f;
}

TEST_CASE("A cone strikes an enemy whose body reaches into it", "[bottankfacing]")
{
    // A 45 degree cone: at 6 yd a body of 3 yd fills 30 degrees to each side of its centre.
    REQUIRE(std::fabs(ConeReach::HalfAngle(6.0f, 3.0f) - 30.0f * Deg) < 1e-3f);
    REQUIRE(BotConeFacing::Hit(0.0f, { 50.0f * Deg, 6.0f, 3.0f }, 22.5f * Deg, 0.0f));
    REQUIRE_FALSE(BotConeFacing::Hit(0.0f, { 55.0f * Deg, 6.0f, 3.0f }, 22.5f * Deg, 0.0f));
    REQUIRE_FALSE(BotConeFacing::Hit(0.0f, { 50.0f * Deg, 6.0f, 0.0f }, 22.5f * Deg, 0.0f));
    REQUIRE(ConeReach::Widened(300.0f * Deg, 2.0f, 3.0f) < 360.0f * Deg);
}
