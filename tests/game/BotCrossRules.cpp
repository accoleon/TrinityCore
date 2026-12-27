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
#include "BotCrossRules.h"

using namespace BotCrossRules;

TEST_CASE("BotCrossRules: a hop's ends", "[bots][cross]")
{
    REQUIRE(HopYields(true, false, false));
    REQUIRE(HopYields(false, true, false));
    // The member's own recovery order crosses the link in a wipe.
    REQUIRE_FALSE(HopYields(false, true, true));
    REQUIRE(HopYields(true, true, true));
    REQUIRE(HopEndOf(3.0f, true) == HopEnd::Crossed);
    REQUIRE(HopEndOf(3.1f, true) == HopEnd::TimedOut);
    REQUIRE(HopEndOf(3.1f, false) == HopEnd::Open);

    // Teleported 320 yd off while it walked to the object of a link of 162 yd: the hop is over. After the use the script moves it.
    REQUIRE(TakenElsewhere(false, 320.0f, 354.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(true, 320.0f, 354.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(false, 6.0f, 160.0f, 162.0f));
    REQUIRE_FALSE(TakenElsewhere(false, 320.0f, 5.0f, 162.0f));

    REQUIRE(FirstLegDone(false, 9.0f, 0.5f, 20.0f, 10.0f));
    REQUIRE(FirstLegDone(false, 9.0f, 5.0f, 10.0f, 10.0f));
    REQUIRE_FALSE(FirstLegDone(false, 0.5f, 0.6f, 10.1f, 10.0f));
    // A swimmer under the surface point is not there yet.
    REQUIRE_FALSE(FirstLegDone(true, 20.0f, 0.0f, 5.0f, 10.0f));
    REQUIRE(FirstLegDone(true, 1.0f, 0.9f, 20.0f, 10.0f));
}
