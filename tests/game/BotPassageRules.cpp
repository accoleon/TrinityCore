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
#include "BotPassageRules.h"

using namespace BotPassageRules;

TEST_CASE("BotPassageRules: a party on a clear way walks on without its concealment", "[bots][passage]")
{
    REQUIRE(WalksExposed(true, false));
    REQUIRE_FALSE(WalksExposed(true, true));
    REQUIRE_FALSE(WalksExposed(false, false));
    // The way east of a pair that walks between two places stays outside its reach wherever on its walk it is.
    std::vector<Point> const way{ { 4478.0f, -5511.0f }, { 4481.0f, -5490.0f }, { 4488.0f, -5468.0f }, { 4493.0f, -5448.0f }, { 4497.0f, -5430.0f } };
    for (Passed const& at : std::vector<Passed>{ { 4453.5f, -5487.0f, 18.5f }, { 4458.0f, -5487.0f, 18.5f }, { 4462.0f, -5468.0f, 18.5f },
        { 4466.5f, -5460.0f, 18.5f }, { 4472.6f, -5436.0f, 18.5f }, { 4475.5f, -5419.0f, 18.5f } })
        REQUIRE(WayClear(way, { at }));
}
