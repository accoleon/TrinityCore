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
#include "BotRaidBuffs.h"

using namespace BotRaidBuffs;

TEST_CASE("BotRaidBuffs: a raid buff that missed a member is cast again soon, then ever later", "[bots][raidbuffs]")
{
    // The cast left one member without the buff: a few seconds, ten seconds, then a minute between repeats.
    Repeat book = RepeatNoted(Repeat(), 1, 0, 1000);
    REQUIRE(RepeatWaitMs(book, 1) == 3000);
    book = RepeatNoted(book, 1, 3000, 4000);
    REQUIRE(RepeatWaitMs(book, 1) == 10000);
    book = RepeatNoted(book, 1, 10000, 14000);
    REQUIRE(RepeatWaitMs(book, 1) == 60000);
    book = RepeatNoted(book, 1, 60000, 74000);
    REQUIRE(RepeatWaitMs(book, 1) == 60000);
    // Another count of members lacks it: a new need.
    REQUIRE(RepeatWaitMs(book, 2) == 3000);
}

TEST_CASE("BotRaidBuffs: a need long after the last cast is a new one", "[bots][raidbuffs]")
{
    Repeat book = RepeatNoted(Repeat(), 1, 0, 1000);
    // The buff landed; minutes later one member lacks it again.
    book = RepeatNoted(book, 1, 200000, 201000);
    REQUIRE(book.Unchanged == 0);
    REQUIRE(RepeatWaitMs(book, 1) == 3000);
}

TEST_CASE("BotRaidBuffs: a member is waited for only while the caster of its buff stands in reach", "[bots][raidbuffs]")
{
    REQUIRE(WorthWaiting(0.0f));
    REQUIRE(WorthWaiting(REACH_YD));
    // The caster stands beside the tank a corridor away from the members that were reborn at the entrance, or nobody knows the spell.
    REQUIRE_FALSE(WorthWaiting(330.0f));
    REQUIRE_FALSE(WorthWaiting(-1.0f));
}
