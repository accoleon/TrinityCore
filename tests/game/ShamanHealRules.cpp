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
#include "ShamanHealRules.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("Resurgence refunds a percent of maximum mana per spell", "[ShamanHeal]")
{
    // a logged shaman of 283920 maximum mana gains 2271, 1363 and 568
    CHECK_THAT(283920.0 * ShamanHealRules::ResurgenceManaPct(77472) / 100.0, WithinAbs(2271.0, 1.0));
    CHECK_THAT(283920.0 * ShamanHealRules::ResurgenceManaPct(61295) / 100.0, WithinAbs(1363.0, 1.0));
    CHECK_THAT(283920.0 * ShamanHealRules::ResurgenceManaPct(1064) / 100.0, WithinAbs(568.0, 1.0));
    CHECK(ShamanHealRules::ResurgenceManaPct(5394) == 0.0f);
}

TEST_CASE("An Ancestor casts the heal similar to the shaman's", "[ShamanHeal]")
{
    CHECK(ShamanHealRules::AncestorHeal(61295) == 447415);
    CHECK(ShamanHealRules::AncestorHeal(ShamanHealRules::UnleashLife) == 447415);
    CHECK(ShamanHealRules::AncestorHeal(77472) == 1223391);
    for (uint32_t spellId : { 1064u, 73920u, 5394u, 1267068u, 108280u })
        CHECK(ShamanHealRules::AncestorHeal(spellId) == 447433);
    CHECK(ShamanHealRules::AncestorHeal(188389) == 0);
}

TEST_CASE("Hydrobubble's absorb decays to nothing over its thirty steps", "[ShamanHeal]")
{
    double left = 3000.0;
    for (int i = 0; i < 15; ++i)
        left = ShamanHealRules::DecayedAbsorb(left, 100.0);
    CHECK_THAT(left, WithinAbs(1500.0, 0.01));
    // damage has taken part of it: the decay never goes below nothing
    left = 40.0;
    CHECK(ShamanHealRules::DecayedAbsorb(left, 100.0) == 0.0);
}

TEST_CASE("Nature's Guardian heals more with Natural Harmony", "[ShamanHeal]")
{
    CHECK_THAT(ShamanHealRules::NaturesGuardianPct(40.0, 0.0), WithinAbs(40.0, 0.001));
    CHECK_THAT(ShamanHealRules::NaturesGuardianPct(40.0, 25.0), WithinAbs(50.0, 0.001));
}
