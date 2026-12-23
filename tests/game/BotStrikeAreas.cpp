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

#include "BotStrikeAreas.h"
#include <set>

using BotStrikeAreas::Rows;
using BotStrikeAreas::StrikeOf;

TEST_CASE("Strike areas: the row whose aura the caster has comes before the one without, in either order", "[botstrikearea]")
{
    constexpr uint32 SPELL = 10, OTHER = 11, PLAIN = 20, WITH_AURA = 21, AURA = 30;
    std::set<uint32> auras;
    auto const has = [&](uint32 aura) { return auras.count(aura) != 0; };
    Rows first, last;
    first.emplace(SPELL, BotStrikeAreas::StrikeArea{ WITH_AURA, AURA });
    first.emplace(SPELL, BotStrikeAreas::StrikeArea{ PLAIN, 0 });
    last.emplace(SPELL, BotStrikeAreas::StrikeArea{ PLAIN, 0 });
    last.emplace(SPELL, BotStrikeAreas::StrikeArea{ WITH_AURA, AURA });
    for (Rows const* const rows : { &first, &last })
    {
        auras.clear();
        CHECK(StrikeOf(*rows, SPELL, has) == PLAIN);
        auras.insert(AURA);
        CHECK(StrikeOf(*rows, SPELL, has) == WITH_AURA);
        CHECK(StrikeOf(*rows, OTHER, has) == 0);
    }
    Rows only;
    only.emplace(SPELL, BotStrikeAreas::StrikeArea{ WITH_AURA, AURA });
    auras.clear();
    CHECK(StrikeOf(only, SPELL, has) == 0);
}

TEST_CASE("Strike areas: a row whose aura is the spell itself is a worn proc's", "[botstrikearea]")
{
    CHECK(BotStrikeAreas::IsProc(30, { 21, 30 }));
    CHECK_FALSE(BotStrikeAreas::IsProc(10, { 21, 30 }));
    CHECK_FALSE(BotStrikeAreas::IsProc(10, { 20, 0 }));
}
