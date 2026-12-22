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
#include "LeechRules.h"

TEST_CASE("Leech pulses", "[Leech]")
{
    LeechRules::Pulse pulse;

    SECTION("one heal per pulse for everything collected since the last")
    {
        pulse.Add(1000.0);
        REQUIRE(pulse.Update(600, true) == 0);
        pulse.Add(500.0);
        REQUIRE(pulse.Update(599, true) == 0);
        REQUIRE(pulse.Update(1, true) == 1500);
        REQUIRE(pulse.Update(LeechRules::PulseMs, true) == 0);
    }

    SECTION("what a pulse at full health held is lost")
    {
        pulse.Add(1000.0);
        REQUIRE(pulse.Update(LeechRules::PulseMs, false) == 0);
        pulse.Add(200.0);
        REQUIRE(pulse.Update(LeechRules::PulseMs, true) == 200);
    }

    SECTION("a long update keeps the period")
    {
        pulse.Add(100.0);
        REQUIRE(pulse.Update(LeechRules::PulseMs + 700, true) == 100);
        pulse.Add(50.0);
        REQUIRE(pulse.Update(500, true) == 50);
    }

    SECTION("fractions below one health point add up")
    {
        for (int i = 0; i < 10; ++i)
            pulse.Add(0.25);
        REQUIRE(pulse.Update(LeechRules::PulseMs, true) == 2);
    }

    SECTION("death drops it")
    {
        pulse.Add(100.0);
        pulse.Clear();
        REQUIRE(pulse.Update(LeechRules::PulseMs, true) == 0);
    }
}
