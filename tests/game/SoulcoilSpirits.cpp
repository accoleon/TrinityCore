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

#include "../../src/server/scripts/Spells/soulcoil_spirits.h"

#include <algorithm>

using namespace SoulcoilSpirits;

TEST_CASE("Five spirits of one use shield five members once each", "[Soulcoil]")
{
    std::vector<uint64> const party = { 1, 2, 3, 4, 5 };
    Served served;
    // the last candidate each time: whichever one is drawn, a member the use has shielded is not drawn again, barrier used up or not
    for (std::size_t spirit = 0; spirit < party.size(); ++spirit)
    {
        std::vector<uint64> const open = Candidates(party, served);
        REQUIRE(open.size() == party.size() - spirit);
        CHECK(std::ranges::none_of(open, [&](uint64 member) { return served.contains(member); }));
        served.insert(open.back());
    }
    CHECK(served.size() == 5);
}

TEST_CASE("With fewer allies in reach than spirits the rest go to any of them", "[Soulcoil]")
{
    Served const served = { 1, 2 };
    CHECK(Candidates({ 1, 2 }, served) == std::vector<uint64>{ 1, 2 });
    CHECK(Candidates({ 1, 2, 3 }, served) == std::vector<uint64>{ 3 });
    CHECK(Candidates({}, served).empty());
}

TEST_CASE("The spirit of an ally's death goes to any ally", "[Soulcoil]")
{
    CHECK(Candidates({ 1, 2, 3 }, {}).size() == 3);
}
