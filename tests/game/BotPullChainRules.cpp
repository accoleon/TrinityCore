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

#include "BotPullChainRules.h"

using namespace BotPullChainRules;

TEST_CASE("BotPullChainRules: the tags of a moved stand and the tag begun after the puller turned back", "[bots][pullchain]")
{
    REQUIRE(KeepsTags(10.0f));          // the +24 first gather's stand, trimmed: (4303, -5033) to (4313, -5033)
    REQUIRE_FALSE(KeepsTags(88.0f));    // the stand moved to the Spirit of Hunger
    // 25 yd to the shot, 45 yd from the pack to the stand, both sped up; the puller has 30 yd left
    REQUIRE(TagsLate(25.0f, 45.0f, 11.9f, 30.0f, 11.9f));
    REQUIRE_FALSE(TagsLate(45.0f, 55.0f, 7.0f, 30.0f, 11.9f));
    REQUIRE_FALSE(TagsLate(25.0f, 45.0f, 7.0f, 0.0f, 7.0f));    // the stand began
    REQUIRE(TagWaits(60.0f, 19.0f));            // the creature would chase the puller for the draw's rest
    REQUIRE_FALSE(TagWaits(60.0f, 12.0f));
    REQUIRE_FALSE(TagWaits(17.0f, 6.0f));
    REQUIRE_FALSE(TagWaits(0.0f, 0.0f));
    REQUIRE(TagLands(10.0f, 7.0f));
    REQUIRE_FALSE(TagLands(25.0f, 7.0f));
}

TEST_CASE("BotPullChainRules: the members fight once the pack has had its time to close on the stand", "[BotPullChainRules]")
{
    CHECK_FALSE(CollapseSpent(0, false));
    CHECK_FALSE(CollapseSpent(COLLAPSE_MS - 1, false));
    CHECK(CollapseSpent(COLLAPSE_MS, false));
    // A pack on its way to a boss is not fought at the stand.
    CHECK_FALSE(CollapseSpent(COLLAPSE_MS * 3, true));
}
