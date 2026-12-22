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

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/earthquake_targets.h"

using namespace DenOfNalorakkEarthquake;

TEST_CASE("Earthquake lands on two players in turns, never the tank", "[Earthquake]")
{
    auto const player = [](uint32 id) { return ObjectGuid::Create<HighGuid::Player>(id); };
    GuidVector const first = Choose({ { player(1), true, false }, { player(2), false, false }, { player(3), false, false },
        { player(4), false, false }, { player(5), false, false } }, 2);
    CHECK(first == GuidVector{ player(2), player(3) });
    // the pair of the last cast waits
    CHECK(Choose({ { player(2), false, true }, { player(4), false, false }, { player(3), false, true }, { player(1), true, false },
        { player(5), false, false } }, 2) == GuidVector{ player(4), player(5) });
    // too few others: one of the last pair again
    CHECK(Choose({ { player(2), false, true }, { player(1), true, false }, { player(5), false, false } }, 2) == GuidVector{ player(5), player(2) });
    CHECK(Choose({ { player(1), true, false } }, 2).empty());
}
