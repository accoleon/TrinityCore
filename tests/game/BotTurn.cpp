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
#include "BotTurn.h"

TEST_CASE("A bot waits for its turn only while nothing it answers has happened", "[BotTurn]")
{
    BotTurn last;
    last.Slot = 40; last.Wakes = 3; last.Ms = 1000; last.NextActionMs = 1200; last.Alive = true; last.OnGcd = true;
    BotTurn now = last;
    now.Ms = 1010;
    CHECK_FALSE(BotTurn::Due(last, now));

    SECTION("the next interval") { now.Slot = 41; CHECK(BotTurn::Due(last, now)); }
    SECTION("an enemy cast or a member struck low") { now.Wakes = 4; CHECK(BotTurn::Due(last, now)); }
    SECTION("the end of the global cooldown") { now.OnGcd = false; CHECK(BotTurn::Due(last, now)); }
    SECTION("a cast begun or ended") { now.Casting = true; CHECK(BotTurn::Due(last, now)); }
    SECTION("death") { now.Alive = false; CHECK(BotTurn::Due(last, now)); }
    SECTION("the end of the rotation's wait, once")
    {
        now.Ms = 1200;
        CHECK(BotTurn::Due(last, now));
        BotTurn next = now;
        next.Ms = 1210;
        CHECK_FALSE(BotTurn::Due(now, next));
    }
}
