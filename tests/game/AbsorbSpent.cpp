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

#include "SpellAuraEffects.h"

TEST_CASE("Absorb: a fraction of a point left absorbs nothing", "[absorb]")
{
    CHECK(AuraEffect::IsAbsorbSpent(0.0));
    CHECK(AuraEffect::IsAbsorbSpent(-3.0));
    CHECK(AuraEffect::IsAbsorbSpent(73211.62 - double(int32(73211.62))));
    CHECK_FALSE(AuraEffect::IsAbsorbSpent(1.0));
    CHECK_FALSE(AuraEffect::IsAbsorbSpent(73211.62));
}
