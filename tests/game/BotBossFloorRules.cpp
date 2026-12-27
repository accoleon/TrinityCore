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
#include "BotBossFloorRules.h"

using namespace BotBossFloorRules;

namespace
{
    // The Sentinel of Winter's floor, the pack's stand 45 yd of walk before it, and its spot.
    constexpr Floor Arena{ { 4582.0f, -5210.0f }, 29.0f };
}

TEST_CASE("Boss floor rules: a melee member strikes from the floor or not at all", "[botbossfloor]")
{
    // A creature on the floor, and one a step outside it that the member reaches from the rim.
    CHECK(StruckFromFloor(0.0f, 5.8f));
    CHECK(StruckFromFloor(4.8f, 5.8f));
    CHECK_FALSE(StruckFromFloor(5.0f, 5.8f));
    // The casters of the carried pack as the boss is begun: 21 and 37 yd past the blizzard's edge.
    CHECK_FALSE(StruckFromFloor(OutYd(Arena, { 4547.5f, -5258.5f }), 6.3f));
    CHECK_FALSE(StruckFromFloor(OutYd(Arena, { 4545.5f, -5265.5f }), 6.3f));
    // Pack creatures that came in to the puller at its place.
    CHECK(StruckFromFloor(OutYd(Arena, { 4567.0f, -5224.7f }), 6.3f));
    // A creature on the floor is struck however short the reach is.
    CHECK(StruckFromFloor(0.0f, 0.0f));
    CHECK_FALSE(StruckFromFloor(0.5f, 1.0f));
}
