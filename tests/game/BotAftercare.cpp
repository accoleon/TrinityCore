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

#include "BotAftercare.h"

using namespace BotAftercare;

TEST_CASE("Aftercare: who is healed after the fight", "[botaftercare]")
{
    CHECK(Heals(83.0f, 90.0f));
    CHECK(Heals(79.0f, 5.0f));
    CHECK_FALSE(Heals(95.0f, 20.0f));
    CHECK_FALSE(Heals(60.0f, 0.0f));    // no effect on it: the rotation's own rows
    CHECK(Deadly(83.0f, 90.0f));
    CHECK_FALSE(Deadly(83.0f, 40.0f));
    CHECK_FALSE(Deadly(10.0f, 0.0f));
}

TEST_CASE("Aftercare: the member its effects leave the least comes first", "[botaftercare]")
{
    CHECK(First({ { 70.0f, 10.0f }, { 95.0f, 90.0f }, { 20.0f, 0.0f } }) == std::size_t(1));
    CHECK_FALSE(First({ { 100.0f, 10.0f }, { 50.0f, 0.0f } }));
}

TEST_CASE("Aftercare: the heal that gives the most a second, not beyond what is missing", "[botaftercare]")
{
    std::vector<Heal> const heals = { { 1, 2500, 60.0f }, { 2, 1500, 40.0f }, { 3, 0, 25.0f } };
    CHECK(Pick(heals, 80.0f, 0.0f) == std::size_t(1));
    CHECK(Pick(heals, 20.0f, 0.0f) == std::size_t(1));
    CHECK(Pick({ { 1, 2500, 60.0f }, { 3, 0, 25.0f } }, 20.0f, 0.0f) == std::size_t(1));
    CHECK_FALSE(Pick({}, 50.0f, 10.0f));
    CHECK_FALSE(Pick(heals, 0.0f, 0.0f));
}

TEST_CASE("Aftercare: a healer behind its tank stands for a member in danger only", "[botaftercare]")
{
    // At full health under a deadly bleed: healed beside the tank, on the way after it otherwise.
    CHECK(Holds(100.0f, 162.0f, false));
    CHECK_FALSE(Holds(100.0f, 162.0f, true));
    CHECK_FALSE(Holds(BEHIND_PCT, 162.0f, true));
    CHECK(Holds(59.0f, 162.0f, true));
    CHECK_FALSE(Holds(59.0f, 0.0f, true));
}
