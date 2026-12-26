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
#include "RefractionRules.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("Refractive Images prevents a part of a hit and delays the same part of the rest", "[RefractionRules]")
{
    // a logged hit at 10%: 171619 taken at once and 19068 delayed, dealt as 2384 a tick
    RefractionRules::Split const hit = RefractionRules::SplitHit(211874.0, 10.0);
    CHECK_THAT(211874.0 - hit.Prevented - hit.Delayed, WithinAbs(171618.0, 2.0));
    CHECK_THAT(hit.Delayed, WithinAbs(19068.0, 2.0));
    CHECK_THAT(RefractionRules::TickOf(hit.Delayed), WithinAbs(2384.0, 1.0));

    // Amplified Refraction: 30%
    RefractionRules::Split const amplified = RefractionRules::SplitHit(1000.0, 30.0);
    CHECK_THAT(amplified.Prevented, WithinAbs(300.0, 1e-6));
    CHECK_THAT(amplified.Delayed, WithinAbs(210.0, 1e-6));
}

TEST_CASE("The refracted pool is empty after its ticks", "[RefractionRules]")
{
    for (double const pool : { 1.0, 7.0, 8.0, 19068.0, 73649.0 })
    {
        double left = pool;
        double const tick = RefractionRules::TickOf(pool);
        for (int i = 0; i < RefractionRules::Ticks; ++i)
            left -= tick;
        CHECK(left <= 0.0);
        CHECK(left > -double(RefractionRules::Ticks));
    }
    CHECK(RefractionRules::TickOf(0.0) == 0.0);
    CHECK(RefractionRules::SplitHit(-5.0, 10.0).Delayed == 0.0);
}
