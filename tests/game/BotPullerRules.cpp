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

#include "BotPullerRules.h"

using namespace BotPullerRules;

TEST_CASE("BotPullerRules: the pull brought to a fight waits while the puller's health would stop its gather", "[bots][puller]")
{
    // 80.9 percent as the fight was left for route pull 6, 44.6 as it was picked: the chain began and ended five times in 0.8 s.
    REQUIRE_FALSE(OverlapWaits(6, 80.9f, 45.0f));
    REQUIRE(OverlapWaits(6, 44.6f, 45.0f));
    REQUIRE_FALSE(OverlapWaits(6, 50.8f, 45.0f));
    // A pull out of a fight has its own holds.
    REQUIRE_FALSE(OverlapWaits(0, 44.6f, 45.0f));
}
