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

#include "BotConeStand.h"

TEST_CASE("Cone stand: a place is kept while the boss is in reach, and beside the cone once that is due", "[botconestand]")
{
    constexpr float Near = 9.0f;
    constexpr float Half = 1.05f;
    using BotConeStand::Keeps;

    SECTION("due within the lead only")
    {
        REQUIRE(BotConeStand::Due(0));
        REQUIRE(BotConeStand::Due(BotConeStand::LEAD_MS));
        REQUIRE_FALSE(BotConeStand::Due(BotConeStand::LEAD_MS + 1));
    }
    SECTION("ahead of the boss or far out while no cone is due")
    {
        REQUIRE(Keeps(12.0f, 0.0f, Near, Half, false, 0.0f));
        REQUIRE(Keeps(25.0f, 0.0f, Near, Half, false, 0.0f));
        REQUIRE_FALSE(Keeps(12.0f, 0.0f, Near, Half, true, 0.0f));
        REQUIRE_FALSE(Keeps(25.0f, 3.0f, Near, Half, true, 0.0f));
    }
    SECTION("beside the cone and close to the boss as it comes")
    {
        REQUIRE(Keeps(12.0f, Half + BotConeStand::EDGE_RAD + 0.01f, Near, Half, true, 0.0f));
        REQUIRE_FALSE(Keeps(12.0f, Half + BotConeStand::EDGE_RAD - 0.01f, Near, Half, true, 0.0f));
    }
    SECTION("never in its melee range, nor out of reach")
    {
        for (bool const due : { false, true })
        {
            REQUIRE_FALSE(Keeps(8.0f, 3.0f, Near, Half, due, 0.0f));
            REQUIRE_FALSE(Keeps(30.0f, 3.0f, Near, Half, due, 0.0f));
        }
    }
    SECTION("a member that stands has a little more room")
    {
        REQUIRE(Keeps(8.0f, 0.0f, Near, Half, false, 1.5f));
        REQUIRE(Keeps(27.0f, 0.0f, Near, Half, false, 1.5f));
    }
}

TEST_CASE("Cone stand: a cast is finished before the walk unless the cone comes and the boss is far", "[botconestand]")
{
    // A healer knocked 26 yd out of its place heals until the cone is due.
    REQUIRE(BotConeStand::FinishesCast(false, 35.4f, 9.0f));
    REQUIRE_FALSE(BotConeStand::FinishesCast(true, 35.4f, 9.0f));
    REQUIRE(BotConeStand::FinishesCast(true, 12.0f, 9.0f));
}
