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
#include "BotPrePull.h"

using namespace BotPrePull;

TEST_CASE("BotPrePull: the openers land just after the countdown", "[bots][prepull]")
{
    REQUIRE(LandMs(1000, 5000, 400) == 6400);
    REQUIRE(LandMs(0, 5000, 0) == 5000);
}

TEST_CASE("BotPrePull: a precast is due when its cast ends at the openers' moment", "[bots][prepull]")
{
    uint32 const land = 100000;
    // A 2 s cast starts at land - 2000.
    REQUIRE_FALSE(OpenerDue(land - 2500, land, 2000));
    REQUIRE(OpenerDue(land - 2100, land, 2000));     // within one rotation interval ahead
    REQUIRE(OpenerDue(land - 2000, land, 2000));
    REQUIRE(OpenerDue(land - 100, land, 2000));      // late, but still in the window
    REQUIRE(OpenerDue(land + 1500, land, 2000));
    REQUIRE_FALSE(OpenerDue(land + 1600, land, 2000));
    // An instant is due at the moment itself.
    REQUIRE_FALSE(OpenerDue(land - 300, land, 0));
    REQUIRE(OpenerDue(land - 200, land, 0));
    // A negative cast time (a modifier past the base) reads as an instant.
    REQUIRE(OpenerDue(land, land, -50));
}

TEST_CASE("BotPrePull: the cooldown reserve", "[bots][prepull]")
{
    uint32 const twoMinutes = 120000;
    // Outside an instance and in a boss fight nothing is held.
    REQUIRE(Reserve(false, false, true, true, true, 0, twoMinutes) == ReserveWhy::NotInInstance);
    REQUIRE(Reserve(true, true, true, true, true, 0, twoMinutes) == ReserveWhy::BossFight);
    REQUIRE_FALSE(ReserveHolds(ReserveWhy::BossFight));
    // An instance with no guided run keeps the old rule: held out of every boss fight.
    REQUIRE(Reserve(true, false, false, false, false, 0, twoMinutes) == ReserveWhy::NoGuidedRun);
    REQUIRE(ReserveHolds(ReserveWhy::NoGuidedRun));
    // The guided run's last boss is down: spend freely.
    REQUIRE(Reserve(true, false, true, true, false, 0, twoMinutes) == ReserveWhy::NoBossLeft);
    REQUIRE_FALSE(ReserveHolds(ReserveWhy::NoBossLeft));
    // A raid haste spell waits for the boss however far it is.
    REQUIRE(Reserve(true, false, true, true, true, 10 * 60000, 300000) == ReserveWhy::RaidHaste);
    REQUIRE(ReserveHolds(ReserveWhy::RaidHaste));
    // A two-minute cooldown: held when the boss is 60 s off, spent when it is 3 min off.
    REQUIRE(Reserve(true, false, false, true, true, BossEtaMs(360.0f, 6.0f), twoMinutes) == ReserveWhy::BossWithinCooldown);
    REQUIRE(Reserve(true, false, false, true, true, BossEtaMs(1080.0f, 6.0f), twoMinutes) == ReserveWhy::BossBeyondCooldown);
    REQUIRE_FALSE(ReserveHolds(ReserveWhy::BossBeyondCooldown));
    REQUIRE(BossEtaMs(360.0f, 6.0f) == 60000);
    REQUIRE(BossEtaMs(-5.0f, 6.0f) == 0);
}
