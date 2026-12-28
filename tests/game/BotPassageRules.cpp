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
#include "BotShelterPlan.h"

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

TEST_CASE("BotPassageRules: a short calm holds the way to the ridge with the party's speed", "[bots][passage]")
{
    // From the snow field to the ridge: the walk, the concealment on the way and the shelter beyond its end.
    uint32 const walkMs = 17500, shelterMs = 3300;
    auto const needs = [&](float share, float sec)
    {
        return walkMs + TAKE_NEEDS_MS - HurrySavesMs(share, sec, walkMs, TAKE_NEEDS_MS) + BotShelterPlan::PassedLeadMs(shelterMs);
    };
    // Stampeding Roar takes the party along in a calm it would wait out without it.
    REQUIRE(needs(0.0f, 0.0f) <= 22000);
    REQUIRE(needs(0.0f, 0.0f) > 19000);
    REQUIRE(needs(0.6f, 8.0f) <= 19000);
    REQUIRE(needs(0.6f, 8.0f) > 15000);
    // Vampiric Speed gives too little to be spent on it.
    REQUIRE(needs(0.2f, 5.0f) == needs(0.0f, 0.0f));
}

TEST_CASE("BotPassageRules: the party's speed is cast before a concealment laid at the start", "[bots][passage]")
{
    REQUIRE(HurriesConcealed(Means::Conceal, 0, false));
    REQUIRE_FALSE(HurriesConcealed(Means::Conceal, 0, true));
    REQUIRE_FALSE(HurriesConcealed(Means::Conceal, 3, false));
    REQUIRE_FALSE(HurriesConcealed(Means::Walk, 0, false));
    REQUIRE(WaitsForHurry(0));
    REQUIRE_FALSE(WaitsForHurry(HURRY_WAIT_MS));
    // Stampeding Roar on a way of 90 yd at a run.
    REQUIRE(HurrySavesMs(0.6f, 8.0f, 12889, TAKE_NEEDS_MS) == 3600);
}
