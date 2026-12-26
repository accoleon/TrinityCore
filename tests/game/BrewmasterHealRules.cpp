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
#include "BrewmasterHealRules.h"

using namespace BrewmasterHealRules;

TEST_CASE("Vital Flame heals from the monk's own Fire and Nature damage", "[BrewmasterHeal]")
{
    REQUIRE(VitalFlameHeals({ .FireOrNature = true, .MonkSpell = true, .Damage = 3230.0 }));              // Aflame 1301418
    REQUIRE_FALSE(VitalFlameHeals({ .FireOrNature = false, .MonkSpell = true, .Damage = 22872.0 }));      // Keg Smash 121253
    REQUIRE_FALSE(VitalFlameHeals({ .FireOrNature = true, .MonkSpell = false, .Damage = 8065.0 }));       // Acidbrood Scourge 1310088
    REQUIRE_FALSE(VitalFlameHeals({ .FireOrNature = true, .MonkSpell = true, .PurifiedSpirit = true, .Damage = 9319.0 }));
    REQUIRE_FALSE(VitalFlameHeals({ .FireOrNature = true, .MonkSpell = true, .FuelOnTheFire = true, .Damage = 12000.0 }));
    REQUIRE_FALSE(VitalFlameHeals({ .FireOrNature = true, .MonkSpell = true, .Damage = 0.0 }));
}

// Pools and damage of logged Touches of Death
TEST_CASE("A Touch of Death that deals damage empties the Stagger pool", "[BrewmasterHeal]")
{
    REQUIRE(PoolAfterTouchOfDeath(4210000.0, 599972.0) == 0.0);
    REQUIRE(PoolAfterTouchOfDeath(3790000.0, 511234.0) == 0.0);
    REQUIRE(PoolAfterTouchOfDeath(530000.0, 0.0) == 530000.0);
}

TEST_CASE("Elixir of Determination shields for a share of the last Purifying Brew's clear", "[BrewmasterHeal]")
{
    REQUIRE(ElixirOfDeterminationAbsorb(3000000.0, 30.0, 1300000.0, 8.0) == 900000.0);
    // a small clear, or none yet: the least share of maximum health
    REQUIRE(ElixirOfDeterminationAbsorb(200000.0, 30.0, 1300000.0, 8.0) == 104000.0);
    REQUIRE(ElixirOfDeterminationAbsorb(0.0, 30.0, 1300000.0, 8.0) == 104000.0);
}

TEST_CASE("A sixth Healing Sphere makes the monk take the oldest", "[BrewmasterHeal]")
{
    REQUIRE(SpheresOverLimit(1) == 0);
    REQUIRE(SpheresOverLimit(5) == 0);
    REQUIRE(SpheresOverLimit(6) == 1);
}

TEST_CASE("Each Healing Sphere of Niuzao's Resolve ends on its own time", "[BrewmasterHeal]")
{
    SphereTicks spheres;
    spheres.Add(2);
    spheres.Tick();
    spheres.Add(2);
    REQUIRE(spheres.Count() == 2);
    spheres.Tick();
    REQUIRE(spheres.Count() == 1);
    spheres.Tick();
    REQUIRE(spheres.Count() == 0);
}
