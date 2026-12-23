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
#include "ElementalBlastRules.h"

TEST_CASE("Elemental Blast's buff goes to the shaman", "[ElementalBlast]")
{
    int shaman = 0, ancestor = 0;
    int* const gone = nullptr;
    CHECK(ElementalBlastRules::BuffTaker(&shaman, false, gone) == &shaman);
    CHECK(ElementalBlastRules::BuffTaker(&ancestor, true, &shaman) == &shaman);
    CHECK(ElementalBlastRules::BuffTaker(&ancestor, true, gone) == nullptr);
}

TEST_CASE("Elemental Blast's buff is a missing one first", "[ElementalBlast]")
{
    using Weights = std::array<double, 3>;
    CHECK(ElementalBlastRules::PickWeights<3>({ false, false, false }) == Weights{ 1.0, 1.0, 1.0 });
    CHECK(ElementalBlastRules::PickWeights<3>({ true, false, false }) == Weights{ 0.0, 1.0, 1.0 });
    CHECK(ElementalBlastRules::PickWeights<3>({ true, true, false }) == Weights{ 0.0, 0.0, 1.0 });
    CHECK(ElementalBlastRules::PickWeights<3>({ true, true, true }) == Weights{ 1.0, 1.0, 1.0 });
}
