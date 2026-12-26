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

// The container's erase_if has to be declared before the rule that calls it.
#include <list>
#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/searing_magma_target.h"
#include <array>

TEST_CASE("Searing Magma spares the last two players the totem struck", "[SearingMagma]")
{
    auto const spare = [](std::list<int> candidates, std::array<int, SearingMagmaTarget::SPARED> const& last)
    {
        SearingMagmaTarget::Spare(candidates, std::span<int const>(last), [](int candidate) { return candidate; });
        return candidates;
    };
    CHECK(spare({ 1, 2, 3, 4, 5 }, { 0, 0 }) == std::list<int>{ 1, 2, 3, 4, 5 });
    CHECK(spare({ 1, 2, 3, 4, 5 }, { 3, 0 }) == std::list<int>{ 1, 2, 4, 5 });
    CHECK(spare({ 1, 2, 3, 4, 5 }, { 3, 1 }) == std::list<int>{ 2, 4, 5 });
    // Two are left: they take turns.
    CHECK(spare({ 1, 3 }, { 3, 1 }) == std::list<int>{ 1 });
    CHECK(spare({ 3 }, { 3, 1 }) == std::list<int>{ 3 });
}
