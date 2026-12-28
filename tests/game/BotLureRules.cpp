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
#include "BotLureRules.h"

using namespace BotLureRules;

TEST_CASE("BotLureRules: a member that drew a creature aside leaves as the others come to the way's end", "[bots][passage]")
{
    // With a leap of 36 yards 24 of the 60 are left to run, and the leap takes a second.
    REQUIRE_FALSE(Leaves(50.0f, 60.0f, 36.0f, 7.0f));
    REQUIRE(Leaves(30.0f, 60.0f, 36.0f, 7.0f));
    // Without one it runs behind them, out of the reach of their area heals.
    REQUIRE_FALSE(Leaves(55.0f, 60.0f, 0.0f, 7.0f));
    REQUIRE(Leaves(40.0f, 60.0f, 0.0f, 7.0f));
    // A leap to the end of the way waits until they are a second from it.
    REQUIRE_FALSE(Leaves(10.0f, 30.0f, 36.0f, 7.0f));
    REQUIRE(Leaves(7.0f, 30.0f, 36.0f, 7.0f));
}

TEST_CASE("BotLureRules: the leap goes as far along the way as it reaches and the member sees", "[bots][passage]")
{
    std::vector<Point> const way{ { 4653.0f, -4896.5f }, { 4655.0f, -4892.0f }, { 4665.0f, -4882.0f }, { 4680.0f, -4880.0f }, { 4706.0f, -4880.0f } };
    auto const all = [](Point const&) { return true; };
    Landing const far = LandingOf(way, 4648.0f, -4870.1f, 36.0f, all);
    REQUIRE(far.Next == 4);
    REQUIRE(far.To.X > 4680.0f);
    REQUIRE(far.Yd <= 36.0f);
    Landing const near = LandingOf(way, 4648.0f, -4870.1f, 36.0f, [](Point const& at) { return at.X < 4675.0f; });
    REQUIRE(near.Next == 3);
    REQUIRE(near.To.X < 4675.0f);
    REQUIRE(LandingOf(way, 4648.0f, -4870.1f, 36.0f, [](Point const&) { return false; }).Yd == 0.0f);
}
