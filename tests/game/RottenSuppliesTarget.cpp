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

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/rotten_supplies_target.h"

using Catch::Approx;
using namespace RottenSuppliesTarget;

TEST_CASE("Rotten Supplies spreads over the party", "[RottenSupplies]")
{
    CHECK(Weight(false, std::nullopt) == Approx(1.0));
    CHECK(Weight(true, std::nullopt) == Approx(2.0));
    CHECK(Weight(false, 0) == Approx(0.13));
    CHECK(Weight(false, SpreadMs - 1) == Approx(0.13));
    CHECK(Weight(false, SpreadMs) == Approx(1.0));
    // a member another Gatherer has just hit is no better a target for being the caster's own previous victim
    CHECK(Weight(true, 400) < Weight(false, std::nullopt));
    // with every candidate hit lately the weights are equal: the pick is uniform, it never fails
    CHECK(Weight(false, 400) == Approx(Weight(false, 14000)));
}
