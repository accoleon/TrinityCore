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

#include "GuardianStatRules.h"

using namespace GuardianStatRules;

TEST_CASE("A guardian takes its owner's haste", "[Guardian]")
{
    REQUIRE(HastePct(1.0f) == Catch::Approx(0.0f));
    REQUIRE(HastePct(0.8f) == Catch::Approx(25.0f));
    REQUIRE(HastePct(1.2f) == Catch::Approx(0.0f));
}

TEST_CASE("Guardian swings stand to the Risen Ghoul's as logged", "[Guardian]")
{
    float const ownerAttackPower = 6000.0f;
    float const ghoul = SwingDamage(ownerAttackPower * 0.474f, 2000);
    REQUIRE(ghoul == Catch::Approx(948.0f));
    REQUIRE(SwingDamage(ownerAttackPower * BLOOD_BEAST_ATTACK_POWER, BLOOD_BEAST_SWING) / ghoul == Catch::Approx(3.16f).epsilon(0.01));
    REQUIRE(SwingDamage(ownerAttackPower * RUNE_WEAPON_ATTACK_POWER, RUNE_WEAPON_SWING) / ghoul == Catch::Approx(1.23f).epsilon(0.01));
}

TEST_CASE("A summon hits as its owner does", "[Guardian]")
{
    REQUIRE(HitBonus(0.0f, 15.0f) == Catch::Approx(15.0f));
    REQUIRE(HitBonus(20.0f, 15.0f) == Catch::Approx(20.0f));
}

TEST_CASE("Primal Elementalist raises the Earth Elemental's attack power", "[Guardian]")
{
    REQUIRE(EarthElementalAttackPower(4000.0f, 0.0f) == Catch::Approx(1000.0f));
    REQUIRE(EarthElementalAttackPower(4000.0f, 80.0f) == Catch::Approx(1800.0f));
}
