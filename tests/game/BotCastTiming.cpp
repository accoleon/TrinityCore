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
#include "BotCastTiming.h"

using namespace BotCastTiming;

TEST_CASE("BotCastTiming: a creature's loss reads the pace it is struck at", "[bots][casttiming]")
{
    Loss loss;
    REQUIRE(loss.PerSec(1000) == 0.0);
    // 100000 every half second.
    for (uint32 at = 1000; at <= 11000; at += 500)
        loss.Note(100000.0, at);
    REQUIRE(loss.PerSec(11000) > 180000.0);
    REQUIRE(loss.PerSec(11000) < 240000.0);
    // Three seconds on with nothing on it: half.
    REQUIRE(loss.PerSec(14000) < 0.6 * loss.PerSec(11000));

    Loss young;
    young.Note(500000.0, 1000);
    REQUIRE(young.PerSec(1500) == 0.0);
    // The same creature a minute later is met anew.
    young.Note(100.0, 61000);
    REQUIRE(young.SinceMs == 61000);
}

TEST_CASE("BotCastTiming: a target that dies before the cast lands is known by its pace", "[bots][casttiming]")
{
    REQUIRE(DiesBefore(200000.0, 200000.0, 1500));
    REQUIRE_FALSE(DiesBefore(1000000.0, 200000.0, 1500));
    // Not struck yet, or just now: nothing says it dies.
    REQUIRE_FALSE(DiesBefore(1.0, 0.0, 1500));
    // An instant spell lands at once.
    REQUIRE_FALSE(DiesBefore(200000.0, 200000.0, 0));
}

TEST_CASE("BotCastTiming: a kick waits for the bot's own cast while the enemy's lasts longer", "[bots][casttiming]")
{
    // A cast with 0.8 s left beside an enemy's with 2.5 s left ends first.
    REQUIRE(KickWaits(800, false, 2496));
    REQUIRE_FALSE(KickWaits(1300, false, 2200));
    REQUIRE_FALSE(KickWaits(800, true, 2496));
    REQUIRE_FALSE(KickWaits(0, false, 2496));
}

TEST_CASE("BotCastTiming: a button is ready when it and the spell a talent put in its place are", "[BotCastTiming]")
{
    STATIC_REQUIRE(BotCastTiming::ReadyInMs(0, false, 0) == 0);
    STATIC_REQUIRE(BotCastTiming::ReadyInMs(4000, false, 9000) == 4000);        // nothing is in its place
    STATIC_REQUIRE(BotCastTiming::ReadyInMs(0, true, 9000) == 9000);            // the button shows ready, its spell is not back
    STATIC_REQUIRE(BotCastTiming::ReadyInMs(9000, true, 0) == 9000);
}

TEST_CASE("BotCastTiming: a target left out of sight counts again once it is seen", "[BotCastTiming]")
{
    STATIC_REQUIRE(BotCastTiming::SightBars(500, 30000, false));
    STATIC_REQUIRE(BotCastTiming::SightBars(500, 30000, true));                 // one step does not turn it to and fro
    STATIC_REQUIRE_FALSE(BotCastTiming::SightBars(BotCastTiming::SIGHT_LEAST_MS, 30000, true));
    STATIC_REQUIRE(BotCastTiming::SightBars(20000, 30000, false));
    STATIC_REQUIRE_FALSE(BotCastTiming::SightBars(30000, 30000, false));
}
