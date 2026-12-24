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

#include "BotRootBreak.h"

TEST_CASE("Root break: a cooldown waits until the walk out has to begin", "[BotRootBreak]")
{
    constexpr uint32 WALK_MS = 2000;
    REQUIRE_FALSE(BotRootBreak::Due(true, 4000, WALK_MS, 10000));
    REQUIRE(BotRootBreak::Due(true, int32(WALK_MS + BotRootBreak::REACTION_MS), WALK_MS, 10000));
    REQUIRE(BotRootBreak::Due(true, 1000, WALK_MS, 10000));
}

TEST_CASE("Root break: nothing to end or nothing to leave", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(false, 1000, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, -1, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, BotRootBreak::TOO_LATE_MS - 1, 2000, 10000));
}

TEST_CASE("Root break: a root that ends in time by itself keeps the cooldown", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(true, 2400, 2000, 300));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, 500));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, -1));
}

TEST_CASE("Root break: a member rooted outside its shelter", "[BotRootBreak]")
{
    using BotRootBreak::DueForShelter;
    // Eight seconds before the hazard the party still breaks the prison itself.
    REQUIRE_FALSE(DueForShelter(false, 8000, 2000, 10000));
    // The walk has to begin.
    REQUIRE(DueForShelter(false, 3500, 2000, 10000));
    REQUIRE(DueForShelter(false, 3500, 2000, -1));
    // The root ends in time by itself.
    REQUIRE_FALSE(DueForShelter(false, 3500, 2000, 400));
    // Under the hazard every root but the last moment of one is ended.
    REQUIRE(DueForShelter(true, 0, 2000, 5000));
    REQUIRE_FALSE(DueForShelter(true, 0, 2000, 1500));
}
