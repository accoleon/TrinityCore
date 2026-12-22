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
#include "BotReachTarget.h"

using namespace BotReachTarget;

TEST_CASE("Reach target: the creature beside a dealer whose own target is out of reach", "[botreachtarget]")
{
    REQUIRE(Pick({}) == -1);
    REQUIRE(Pick({ { 10, true, true, false }, { 30, true, true, false }, { 20, true, true, false } }) == 1);
}

TEST_CASE("Reach target: one that is not free or is dead is never struck", "[botreachtarget]")
{
    REQUIRE(Pick({ { 30, false, true, true }, { 0, true, true, false } }) == -1);
    REQUIRE(Pick({ { 30, false, true, false }, { 5, true, false, false } }) == 1);
}

TEST_CASE("Reach target: one in front before one that needs a turn, the last one kept while in front", "[botreachtarget]")
{
    REQUIRE(Pick({ { 90, true, false, false }, { 10, true, true, false } }) == 1);
    REQUIRE(Pick({ { 90, true, true, false }, { 10, true, true, true } }) == 1);
    REQUIRE(Pick({ { 90, true, true, false }, { 10, true, false, true } }) == 0);
}
