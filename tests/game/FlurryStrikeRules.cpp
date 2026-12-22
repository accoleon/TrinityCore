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
#include "FlurryStrikeRules.h"

using namespace FlurryStrikeRules;

TEST_CASE("Flurry Charges launch half as many strikes as waves", "[FlurryStrikes]")
{
    REQUIRE(Strikes(2) == 1);
    REQUIRE(Strikes(12) == 6);
    REQUIRE(Strikes(20) == 10);
    REQUIRE(Strikes(9) == 4);
    REQUIRE(StrikeDelay(1) - StrikeDelay(0) == Milliseconds(300));
    REQUIRE(WaveDelay(1) - WaveDelay(0) == Milliseconds(150));
}
