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
