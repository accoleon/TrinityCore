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
#include "FrostDeathKnightRules.h"
#include "GatheredHitRules.h"

using namespace GatheredHitRules;

TEST_CASE("A second target at full effectiveness gets back what the diminishing takes", "[GatheredHitRules]")
{
    CHECK(FullDamageFactor(1, 16, 20) == 4.0f);
    CHECK(FullDamageFactor(1, 25, 16) == 4.0f);
    CHECK(FullDamageFactor(1, 1, 20) == 1.0f);
    CHECK(FullDamageFactor(0, 16, 20) == 1.0f);
}

TEST_CASE("Killing Machine's chance grows with every critical strike since the last grant", "[GatheredHitRules]")
{
    CHECK(FrostDeathKnightRules::KillingMachineChance(1) == 30.0f);
    CHECK(FrostDeathKnightRules::KillingMachineChance(3) == 90.0f);
    CHECK(FrostDeathKnightRules::KillingMachineChance(4) == 100.0f);
}

TEST_CASE("Cryogenic Chamber gathers hits, not casts, up to its limit", "[GatheredHitRules]")
{
    CHECK(GathersHit(0, 0, 20));
    CHECK(GathersHit(17, 2, 20));
    CHECK_FALSE(GathersHit(17, 3, 20));
    CHECK_FALSE(GathersHit(20, 0, 20));
    CHECK_FALSE(GathersHit(0, 0, 0));
}

TEST_CASE("Hammer of Wrath strikes the talent's targets beside its own", "[GatheredHitRules]")
{
    CHECK(SecondaryTargets(16, 4) == 4);
    CHECK(SecondaryTargets(2, 4) == 2);
    CHECK(SecondaryTargets(16, 0) == 0);
    CHECK(SecondaryTargets(16, -1) == 0);
}
