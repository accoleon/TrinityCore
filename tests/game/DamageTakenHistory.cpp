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
#include "DamageTakenHistory.h"

using Catch::Matchers::WithinAbs;
using namespace std::chrono_literals;

TEST_CASE("The damage a unit took in the last seconds", "[DamageTakenHistory]")
{
    DamageTakenHistory::TimePoint const now{ 1000s };
    DamageTakenHistory history;

    SECTION("nothing taken") { REQUIRE(history.Sum(now, 5s) == 0); }

    SECTION("the absorbed part counts, a hit the shields ate whole does not")
    {
        history.Add(now - 4s, 100, 30);
        history.Add(now - 3s, 0, 500);
        history.Add(now - 1s, 70, 0);
        REQUIRE(history.Sum(now, 5s) == 200);
    }

    SECTION("only the window")
    {
        history.Add(now - 5001ms, 1000, 0);
        history.Add(now - 5000ms, 10, 0);
        history.Add(now, 1, 0);
        REQUIRE(history.Sum(now, 5s) == 11);
        REQUIRE(history.Sum(now, 6s) == 1011);
    }

    SECTION("large hits do not overflow")
    {
        for (int i = 0; i < 4; ++i)
            history.Add(now, 4000000000u, 4000000000u);
        REQUIRE(history.Sum(now, 5s) == 32000000000ull);
    }
}

TEST_CASE("Rewind's tick", "[DamageTakenHistory]")
{
    // The logged Preservation Evoker, 3830 spell power; the logs hold three times this, outside a raid.
    double const minimum = 3830 * 0.4;

    // 980195 damage in 5 s: 176.4 k a tick
    REQUIRE_THAT(RewindRules::TickHeal(980195.0, 30.0, 5, minimum) * 3.0, WithinAbs(176435.0, 1.0));
    REQUIRE_THAT(RewindRules::TickHeal(0.0, 30.0, 5, minimum) * 3.0, WithinAbs(4596.0, 0.1));
    REQUIRE_THAT(RewindRules::TickHeal(20000.0, 30.0, 5, minimum), WithinAbs(minimum, 0.001));
    REQUIRE_THAT(RewindRules::TickHeal(1000.0, 30.0, 0, 5.0), WithinAbs(5.0, 0.001));
}
