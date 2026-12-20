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
    constexpr float SwingArc = 55.0f * Deg;
}

TEST_CASE("Tank facing: the pack in front keeps the target's bearing", "[bottankfacing]")
{
    std::vector<float> const attackers = { 10.0f * Deg, -30.0f * Deg, 60.0f * Deg };
    REQUIRE(BotTankFacing::PackFacing(0.0f, attackers, SwingArc) == 0.0f);
}

TEST_CASE("Tank facing: attackers behind one flank turn the tank toward them inside the swing arc", "[bottankfacing]")
{
    // Target ahead (0), two attackers at 120 and 135 degrees: a turn of at least 45 degrees left brings both in front.
    std::vector<float> const attackers = { 0.0f, 120.0f * Deg, 135.0f * Deg };
    float const facing = BotTankFacing::PackFacing(0.0f, attackers, SwingArc);
    REQUIRE(BotTankFacing::InFront(facing, attackers) == 3);
    REQUIRE(facing > 45.0f * Deg);
    REQUIRE(facing <= SwingArc + 1e-3f);
    // The turn is the smallest that gains them: no more than one step past 45 degrees.
    REQUIRE(facing < 48.0f * Deg);
}

TEST_CASE("Tank facing: an attacker straight behind is left when no turn inside the swing arc reaches it", "[bottankfacing]")
{
    std::vector<float> const attackers = { 0.0f, 180.0f * Deg };
    REQUIRE(BotTankFacing::PackFacing(0.0f, attackers, SwingArc) == 0.0f);
}

TEST_CASE("Tank facing: a surrounded tank turns toward the larger side", "[bottankfacing]")
{
    std::vector<float> const attackers = { 100.0f * Deg, 110.0f * Deg, 120.0f * Deg, -100.0f * Deg };
    float const facing = BotTankFacing::PackFacing(0.0f, attackers, SwingArc);
    REQUIRE(facing > 0.0f);
    REQUIRE(BotTankFacing::InFront(facing, attackers) == 3);
}
