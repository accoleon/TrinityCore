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
#include "SubtletyRules.h"

using Catch::Matchers::WithinAbs;
using namespace SubtletyRules;

TEST_CASE("Shadow Techniques stores a combo point on the second or third white hit", "[SubtletyRules]")
{
    CHECK_FALSE(StoresComboPoint(1, false, true));
    CHECK(StoresComboPoint(2, false, true));
    CHECK_FALSE(StoresComboPoint(2, false, false));
    CHECK(StoresComboPoint(3, false, false));
    CHECK_FALSE(StoresComboPoint(1, true, true));
    CHECK(StoresComboPoint(2, true, false));
}

TEST_CASE("A generator takes the stored combo points the bar has room for", "[SubtletyRules]")
{
    CHECK(StoredPointsTaken(10, 3, 7) == 4);
    CHECK(StoredPointsTaken(2, 3, 7) == 2);
    CHECK(StoredPointsTaken(5, 7, 7) == 0);
    CHECK(StoredPointsTaken(0, 0, 7) == 0);
    CHECK(StoredPointsTaken(3, 8, 7) == 0);
}

TEST_CASE("Taking stored combo points stores one again", "[SubtletyRules]")
{
    CHECK(StoredPointsAfterTake(0) == 0);
    CHECK(StoredPointsAfterTake(1) == 1);
    CHECK(StoredPointsAfterTake(7) == 1);
}

TEST_CASE("Potent Powder raises Black Powder from five combo points", "[SubtletyRules]")
{
    CHECK_THAT(BlackPowderFactor(4, 80.0f, 20.0f, 5), WithinAbs(4.0, 0.001));
    CHECK_THAT(BlackPowderFactor(5, 80.0f, 20.0f, 5), WithinAbs(5.8, 0.001));
    CHECK_THAT(BlackPowderFactor(7, 80.0f, 0.0f, 5), WithinAbs(7.0, 0.001));
}

TEST_CASE("Secret Technique on more targets", "[SubtletyRules]")
{
    CHECK_THAT(SecretTechniqueShare(true, 10, 50.0f, 6), WithinAbs(1.0, 0.001));
    CHECK_THAT(SecretTechniqueShare(false, 5, 50.0f, 6), WithinAbs(0.5, 0.001));
    CHECK_THAT(SecretTechniqueShare(false, 10, 50.0f, 6), WithinAbs(0.35355, 0.001));
    CHECK_THAT(SecretTechniqueShare(false, 10, 50.0f, 0), WithinAbs(0.5, 0.001));
}

TEST_CASE("Lingering Shadow fades over its duration", "[SubtletyRules]")
{
    CHECK(LingeringStacks(0, 50, 18) == 49);
    CHECK(LingeringStacks(1, 50, 18) == 47);
    CHECK(LingeringStacks(9, 50, 18) == 24);
    CHECK(LingeringStacks(18, 50, 18) == 0);
}
