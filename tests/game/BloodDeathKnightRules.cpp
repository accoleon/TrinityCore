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
#include "BloodDeathKnightRules.h"

using namespace BloodDeathKnightRules;

TEST_CASE("Blood Shield leaves out what raises the heal only and stops at its cap", "[Blood]")
{
    REQUIRE(BloodShield(100000, 46.5, 1) == Catch::Approx(46500));
    REQUIRE(BloodShield(140000, 46.5, 1.4) == Catch::Approx(46500));
    REQUIRE(CapShield(600000, 1000000, 50) == Catch::Approx(500000));
    REQUIRE(CapShield(400000, 1000000, 50) == Catch::Approx(400000));
}

TEST_CASE("Death Strike counts the last seconds, never below none", "[Blood]")
{
    REQUIRE(DeathStrikeDamage(std::array<std::int64_t, 5>{ 100, 0, 250, 0, 50 }) == Catch::Approx(400));
    REQUIRE(DeathStrikeDamage(std::array<std::int64_t, 5>{ -100, 0, 250, 0, 0 }) == Catch::Approx(150));
    REQUIRE(DeathStrikeDamage(std::array<std::int64_t, 5>{ -100, 0, 0, 0, 0 }) == Catch::Approx(0));
    REQUIRE(DeathStrikeDamage(std::array<std::int64_t, 5>{ 3000000000, 3000000000, 0, 0, 0 }) == Catch::Approx(6000000000.0));
}

TEST_CASE("Umbilicus Eternus is six times the plague, up to its limit", "[Blood]")
{
    REQUIRE(UmbilicusShield(102814, 6, 1750000) == Catch::Approx(616884));
    REQUIRE(UmbilicusShield(786269, 6, 1750000) == Catch::Approx(2100000));
}

TEST_CASE("Inevitable grows with missing health", "[Blood]")
{
    REQUIRE(InevitablePct(100, 30) == Catch::Approx(0));
    REQUIRE(InevitablePct(67.5, 30) == Catch::Approx(15));
    REQUIRE(InevitablePct(20, 30) == Catch::Approx(30));
}

TEST_CASE("Red Thirst takes 2 s for 10 Runic Power", "[Blood]")
{
    REQUIRE(RedThirstMs(350, 2000, 10) == 7000);
    REQUIRE(RedThirstMs(0, 2000, 10) == 0);
    REQUIRE(RedThirstMs(350, 2000, 0) == 0);
}

TEST_CASE("A rune weapon's share grows with Transfusion", "[Blood]")
{
    REQUIRE(RuneWeaponShare(1.0, 0, 5) == Catch::Approx(1.0 / 3.0));
    REQUIRE(RuneWeaponShare(1.0, 4, 5) == Catch::Approx(0.4));
    REQUIRE(RuneWeaponShare(2.0, 0, 5) == Catch::Approx(1.0 / 6.0));
}

TEST_CASE("Rune of Sanguination grows with the target's missing health up to 80 percent", "[Blood]")
{
    REQUIRE(SanguinationFactor(100, 0) == Catch::Approx(1.0));
    REQUIRE(SanguinationFactor(100, 20) == Catch::Approx(1.2));
    REQUIRE(SanguinationFactor(50, 0) == Catch::Approx(1.625));
    REQUIRE(SanguinationFactor(20, 20) == Catch::Approx(2.448));
    REQUIRE(SanguinationFactor(1, 20) == Catch::Approx(2.448));
}

TEST_CASE("A rune weapon's hit starts from the owner's hit without its critical strike", "[Blood]")
{
    REQUIRE(WithoutCrit(21000, 2.1) == Catch::Approx(10000));
    REQUIRE(WithoutCrit(10000, 1.0) == Catch::Approx(10000));
}

TEST_CASE("Every additional enemy of a chained strike takes the same share", "[Blood]")
{
    float carried = 1.0f;
    for (int index = 0; index < 4; ++index)
    {
        carried *= 0.6f; // the chain lowers the damage once more for each enemy
        REQUIRE(carried * ChainUndo(0.6f, index) == Catch::Approx(0.6f));
    }
    REQUIRE(ChainUndo(0.0f, 2) == Catch::Approx(1.0f));
}

TEST_CASE("Purgatory leaves one health and takes only what a fatal hit has beyond it", "[Blood]")
{
    REQUIRE(PurgatoryTakes(220365, 90960) == 129406);
    REQUIRE(PurgatoryTakes(1522223, 1520158) == 2066);
    REQUIRE(PurgatoryTakes(90960, 90960) == 1);
    // At one health every further hit is taken whole.
    REQUIRE(PurgatoryTakes(118768, 1) == 118768);
    REQUIRE(PurgatoryTakes(500, 90960) == 0);
}
