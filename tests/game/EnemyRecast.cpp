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
#include "tc_catch2.h"

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/enemy_recast.h"

using namespace DenOfNalorakkRecast;

TEST_CASE("An enemy that repeats one spell looks for its next cast on a fixed grid from the last begin", "[EnemyRecast]")
{
    // a 2.5 s cast that ends
    CHECK(NextTry(0, 2500) == 3642);
    // kicked after 1 s: lockouts of 4, 5 and 6 seconds
    CHECK(NextTry(0, 5000) == 6070);
    CHECK(NextTry(0, 6100) == 7284);
    CHECK(NextTry(0, 7300) == 8498);
    // always later than now, and counted from the begin
    CHECK(NextTry(0, 1214) == 2428);
    CHECK(NextTry(10000, 12500) == 13642);
}
