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

#include "SmartCastChecks.h"

TEST_CASE("Cast checks come on a steady beat while engaged", "[SmartCastChecks]")
{
    SmartCastChecks checks;
    checks.Update(50, false);
    CHECK_FALSE(checks.IsDue());

    std::vector<uint32> at;
    for (uint32 now = 0; now <= 12150; now += 50)
    {
        checks.Update(50, true);
        if (checks.IsDue())
            at.push_back(now);
    }

    // the first update in combat is a check, and lateness does not add up
    REQUIRE(at.size() == 11);
    CHECK(at.front() == 0);
    for (std::size_t i = 1; i < at.size(); ++i)
    {
        uint32 const beat = uint32(i) * SmartCastChecks::PERIOD_MS;
        CHECK(at[i] + 50 >= beat);
        CHECK(at[i] <= beat + 50);
    }

    // a new fight starts with a check again
    checks.Update(50, false);
    CHECK_FALSE(checks.IsDue());
    checks.Update(50, true);
    CHECK(checks.IsDue());
}

TEST_CASE("A long update is one check", "[SmartCastChecks]")
{
    SmartCastChecks checks;
    checks.Update(10, true);
    checks.Update(5000, true);
    CHECK(checks.IsDue());
    checks.Update(10, true);
    CHECK_FALSE(checks.IsDue());
}
