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
#include "BotAuraLoss.h"

TEST_CASE("Aura loss: an aura nobody removes takes its full time, an expected dispel ends it", "[botauraloss]")
{
    using namespace BotAuraLoss;
    // Glacial Torment at +24 on a member with 1.1M health: 490k every 2 s, eight ticks.
    Ticks torment{ 490000.0f, 2000, 2000, 8, 0.0f, 16000, 0 };
    CHECK(Loss({ torment }) == 3920000.0f);
    CHECK(Lowest({ torment }, 1100000.0f, 1100000.0f, 0.0f) == 1100000.0f - 3920000.0f);
    // 245k a second of healing answers it tick for tick after the first one.
    CHECK(Lowest({ torment }, 1100000.0f, 1100000.0f, 245000.0f) == 610000.0f);
    torment.RemovedMs = 700;
    CHECK(Loss({ torment }) == 0.0f);
    CHECK(Lowest({ torment }, 900000.0f, 1100000.0f, 0.0f) == 900000.0f);
    torment.RemovedMs = 9400;
    CHECK(Loss({ torment }) == 4 * 490000.0f);
}

TEST_CASE("Aura loss: two auras add up in time order, a partial last tick counts by its share", "[botauraloss]")
{
    using namespace BotAuraLoss;
    Ticks const slow{ 100.0f, 3000, 3000, 2, 0.5f, 7000, 0 };
    Ticks const fast{ 50.0f, 1000, 1000, 3, 0.0f, 3000, 0 };
    CHECK(Loss({ slow, fast }) == 400.0f);
    CHECK(Lowest({ slow, fast }, 1000.0f, 1000.0f, 0.0f) == 600.0f);
    // The healing never lifts a member over its maximum health.
    CHECK(Lowest({ slow }, 1000.0f, 1000.0f, 1000.0f) == 900.0f);
    CHECK(Lowest({}, 700.0f, 1000.0f, 0.0f) == 700.0f);
}

TEST_CASE("Aura loss: a reduction takes its share off the ticks that land while it stands, once", "[botauraloss]")
{
    using namespace BotAuraLoss;
    Ticks aura{ 100.0f, 2000, 2000, 4, 0.5f, 9000, 0 };
    aura.Taken.Steps = { { 5000, 0.5f } };
    // Halved at 2 and 4 s, whole at 6 and 8 s and on the partial tick at 9 s.
    CHECK(Loss({ aura }) == 350.0f);
    CHECK(Lowest({ aura }, 1000.0f, 1000.0f, 0.0f) == 650.0f);
}
