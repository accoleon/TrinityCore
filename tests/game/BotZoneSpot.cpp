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
#include "BotZoneSpot.h"

using namespace BotZoneSpot;

TEST_CASE("A party's protective area goes where it covers the healer and the most members", "[botzonespot]")
{
    // The tank stands alone at the boss, the healer and two damage dealers 20 yd away.
    std::vector<Member> const members = { { { 0.0f, 0.0f }, TankWorth }, { { 20.0f, 0.0f }, HealerWorth }, { { 26.0f, 0.0f } }, { { 31.0f, 0.0f } } };
    std::vector<Spot> const spots = Candidates(members, 8.0f);
    std::optional<std::size_t> const best = Best(spots, members, 8.0f);
    REQUIRE(best);
    for (std::size_t i = 1; i < members.size(); ++i)
        CHECK(Yards(spots[*best], members[i].At) <= 7.0f);
    CHECK(Yards(spots[*best], members[0].At) > 8.0f);
}

TEST_CASE("A protective area goes on the healer when no other member stands near one another", "[botzonespot]")
{
    std::vector<Member> const members = { { { 0.0f, 0.0f }, TankWorth }, { { 0.0f, 25.0f } }, { { 25.0f, 0.0f }, HealerWorth }, { { -25.0f, 0.0f } } };
    std::vector<Spot> const spots = Candidates(members, 8.0f);
    CHECK(spots.size() == members.size());
    std::optional<std::size_t> const best = Best(spots, members, 8.0f);
    REQUIRE(best);
    CHECK(Yards(spots[*best], members[2].At) < 0.1f);
}

TEST_CASE("With no spot in reach there is no area", "[botzonespot]")
{
    CHECK(!Best({}, { { { 0.0f, 0.0f } } }, 8.0f));
    CHECK(!Best({ { 50.0f, 0.0f } }, { { { 0.0f, 0.0f } } }, 8.0f));
}
