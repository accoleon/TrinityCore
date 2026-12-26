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

TEST_CASE("Pack facing: a 90-degree cone turns to the side holding most of the pack", "[bottankfacing]")
{
    // Five enemies at 60..100 degrees, two at -20 and 0, all 4 yd off; a 90-degree, 12-yd cone (Breath of Fire). The body of the one at 0
    // reaches 14 degrees to its side and is struck with the five.
    std::vector<BotPackFacing::Enemy> enemies;
    for (float bearing : { 60.0f, 70.0f, 80.0f, 90.0f, 100.0f, -20.0f, 0.0f })
        enemies.push_back({ bearing * Deg, 4.0f, 1.0f, false });
    std::vector<BotPackFacing::Shape> const cone{ { 45.0f * Deg, 0.0f, 12.0f, 1.0f } };
    float score = 0.0f;
    float const facing = BotPackFacing::Best(0.0f, 3.14159265f, 0.0f, enemies, cone, 0.0f, score);
    REQUIRE(score == 6.0f);
    REQUIRE(BotPackFacing::Struck(facing, enemies, cone.front()) == 6);
}

TEST_CASE("Pack facing: attackers in front outweigh a cone strike the turn would gain", "[bottankfacing]")
{
    // Two attackers in melee reach at 0 and -60 degrees, three enemies at 100..120 out of the cone at 0. A turn to 110
    // strikes the three (0.6) but leaves both attackers behind (-2): the facing keeps both in front.
    std::vector<BotPackFacing::Enemy> enemies{ { 0.0f, 2.0f, 1.0f, true }, { -60.0f * Deg, 2.0f, 1.0f, true } };
    for (float bearing : { 100.0f, 110.0f, 120.0f })
        enemies.push_back({ bearing * Deg, 6.0f, 1.0f, false });
    std::vector<BotPackFacing::Shape> const cone{ { 45.0f * Deg, 0.0f, 12.0f, 0.2f } };
    float score = 0.0f;
    float const facing = BotPackFacing::Best(0.0f, 3.14159265f, 0.0f, enemies, cone, 1.0f, score);
    REQUIRE(BotPackFacing::MeleeInFront(facing, enemies) == 2);
}

TEST_CASE("Pack facing: among equal facings the one nearest the current facing is kept", "[bottankfacing]")
{
    std::vector<BotPackFacing::Enemy> const enemies{ { 0.0f, 3.0f, 1.0f, false }, { 5.0f * Deg, 3.0f, 1.0f, false } };
    std::vector<BotPackFacing::Shape> const cone{ { 45.0f * Deg, 0.0f, 12.0f, 1.0f } };
    float score = 0.0f;
    float const facing = BotPackFacing::Best(0.0f, 3.14159265f, 30.0f * Deg, enemies, cone, 0.0f, score);
    REQUIRE(score == 2.0f);
    REQUIRE(std::fabs(BotTankFacing::AngleDiff(facing, 30.0f * Deg)) < 3.0f * Deg);
}

TEST_CASE("Pack facing: a line strikes the enemies along it", "[bottankfacing]")
{
    // Overwhelming Force's line: width 1.5 yd, 8 yd; enemies along 90 degrees at 2, 4, 6 yd and one at 0 degrees.
    std::vector<BotPackFacing::Enemy> const enemies{ { 90.0f * Deg, 2.0f, 0.5f, false }, { 90.0f * Deg, 4.0f, 0.5f, false },
        { 92.0f * Deg, 6.0f, 0.5f, false }, { 0.0f, 3.0f, 0.5f, false } };
    std::vector<BotPackFacing::Shape> const line{ { 0.0f, 1.5f, 8.0f, 1.0f } };
    float score = 0.0f;
    float const facing = BotPackFacing::Best(0.0f, 3.14159265f, 0.0f, enemies, line, 0.0f, score);
    REQUIRE(score == 3.0f);
    REQUIRE(facing > 70.0f * Deg);
    REQUIRE(facing < 110.0f * Deg);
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

TEST_CASE("Tank facing: a target across the pack is left when most of the pack is behind", "[bottankfacing]")
{
    // Sixteen creatures in reach: with the summoner in the swing arc one or seven of them are in front.
    REQUIRE(BotTankFacing::TurnsFromTarget(1, 16));
    REQUIRE(BotTankFacing::TurnsFromTarget(7, 16));
    REQUIRE_FALSE(BotTankFacing::TurnsFromTarget(8, 16));
    REQUIRE_FALSE(BotTankFacing::TurnsFromTarget(13, 13));
}
