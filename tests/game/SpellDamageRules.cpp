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

#include "SpellDamageRules.h"

using namespace SpellDamageRules;

TEST_CASE("A Lightning Rod takes its percent of the cast's sum", "[SpellDamageRules]")
{
    CHECK(Share(1000000, 8.0f) == 80000);
    CHECK(Share(0, 8.0f) == 0);
    CHECK(Share(-5, 8.0f) == 0);
    CHECK(Share(1000000, 0.0f) == 0);
    // a sum beyond 32 bits
    CHECK(Share(10000000000, 8.0f) == 800000000);
}

TEST_CASE("Resonance adds its percent for each target beyond the first", "[SpellDamageRules]")
{
    CHECK(BonusBeyondFirstTarget(15.0f, 0) == 0.0f);
    CHECK(BonusBeyondFirstTarget(15.0f, 1) == 0.0f);
    CHECK(BonusBeyondFirstTarget(15.0f, 2) == 15.0f);
    CHECK(BonusBeyondFirstTarget(15.0f, 5) == 60.0f);
}

TEST_CASE("Arcane Surge grows with the mana spent", "[SpellDamageRules]")
{
    CHECK(ManaSpentMultiplier(0.0f, 2.0f, 0.0f) == Catch::Approx(1.0f));
    CHECK(ManaSpentMultiplier(50.0f, 2.0f, 0.0f) == Catch::Approx(1.5f));
    CHECK(ManaSpentMultiplier(100.0f, 2.0f, 0.0f) == Catch::Approx(2.0f));
    // Mana Bomb raises the multiple, not the damage at no mana
    CHECK(ManaSpentMultiplier(100.0f, 2.0f, 50.0f) == Catch::Approx(3.0f));
    CHECK(ManaSpentMultiplier(0.0f, 2.0f, 50.0f) == Catch::Approx(1.0f));
    CHECK(ManaSpentMultiplier(120.0f, 2.0f, 0.0f) == Catch::Approx(2.0f));
}

TEST_CASE("Tempest strikes the enemies around its target for a share", "[SpellDamageRules]")
{
    CHECK(SecondaryTargetMultiplier(true, 56.0f) == 1.0f);
    CHECK(SecondaryTargetMultiplier(false, 56.0f) == Catch::Approx(0.56f));
}

TEST_CASE("Implosion explodes only the imps among the demons it picks", "[SpellDamageRules]")
{
    auto first = [](uint32) { return 0u; };
    auto last = [](uint32 n) { return n - 1; };

    CHECK(ImpsPicked(10, 0, 6, last) == 6);
    CHECK(ImpsPicked(4, 0, 6, first) == 4);
    // every other demon is picked before the first imp
    CHECK(ImpsPicked(10, 4, 6, last) == 2);
    CHECK(ImpsPicked(10, 8, 6, last) == 0);
    CHECK(ImpsPicked(10, 8, 6, first) == 6);
    // fewer demons than picks: every imp explodes
    CHECK(ImpsPicked(2, 3, 6, last) == 2);
    CHECK(ImpsPicked(0, 5, 6, first) == 0);
}

TEST_CASE("Fury of Elune strikes the enemy it follows in full and the others by the square root of their number", "[SpellDamageRules]")
{
    CHECK(BeamTargetMultiplier(true, 1) == 1.0f);
    CHECK(BeamTargetMultiplier(true, 13) == 1.0f);
    CHECK(BeamTargetMultiplier(false, 1) == 1.0f);
    CHECK(BeamTargetMultiplier(false, 4) == Catch::Approx(0.5f));
    CHECK(BeamTargetMultiplier(false, 12) == Catch::Approx(0.2887f).epsilon(0.001));
}

TEST_CASE("Anvil and Stave gives less for each attacker beyond the first", "[SpellDamageRules]")
{
    CHECK(AvoidedAttackBrewSeconds(0.5f, 50.0f, 0, 5) == Catch::Approx(0.5f));
    CHECK(AvoidedAttackBrewSeconds(0.5f, 50.0f, 1, 5) == Catch::Approx(0.5f));
    CHECK(AvoidedAttackBrewSeconds(0.5f, 50.0f, 2, 5) == Catch::Approx(0.25f));
    CHECK(AvoidedAttackBrewSeconds(0.5f, 50.0f, 6, 5) == Catch::Approx(0.015625f));
    CHECK(AvoidedAttackBrewSeconds(0.5f, 50.0f, 15, 5) == Catch::Approx(0.015625f));
}

TEST_CASE("Aspect of Harmony is filled by the monk's own strikes", "[SpellDamageRules]")
{
    CHECK(FillsVitality(true, false, false, false));
    CHECK(FillsVitality(false, false, false, true));
    // Harmonic Surge follows a strike and counts
    CHECK(FillsVitality(true, true, true, false));
    // Overwhelming Force, Special Delivery
    CHECK_FALSE(FillsVitality(true, true, false, false));
    // a periodic effect
    CHECK_FALSE(FillsVitality(false, false, false, false));
}
