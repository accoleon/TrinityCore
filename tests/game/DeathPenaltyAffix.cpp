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
#include "DeathPenaltyAffix.h"
#include <array>

TEST_CASE("the affix that sets a keystone death penalty", "[keystone]")
{
    constexpr int32 guile = 147, lindormi = 160;

    CHECK(SelectDeathPenaltyAffix(std::array<int32, 4>{ 10, 9, 0, 0 }, guile, lindormi) == 0);
    CHECK(SelectDeathPenaltyAffix(std::array<int32, 4>{ 10, 9, guile, 0 }, guile, lindormi) == guile);
    CHECK(SelectDeathPenaltyAffix(std::array<int32, 4>{ lindormi, 0, 0, 0 }, guile, lindormi) == lindormi);
    CHECK(SelectDeathPenaltyAffix(std::array<int32, 4>{ lindormi, guile, 0, 0 }, guile, lindormi) == lindormi);
    CHECK(SelectDeathPenaltyAffix(std::array<int32, 4>{ 10, 0, 0, 0 }, 0, lindormi) == 0);
}
