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

TEST_CASE("BotPrePull: the phase of the puller before a boss pull", "[bots][prepull]")
{
    // A member still in combat from the last pack is waited for, bounded, unless the boss fights or the countdown runs.
    REQUIRE(PhaseOf(true, false, false, 0, 0, 0) == Phase::Settle);
    REQUIRE(PhaseOf(true, false, false, SETTLE_MS - 1, 0, 0) == Phase::Settle);
    REQUIRE(PhaseOf(true, false, false, SETTLE_MS, 0, 0) == Phase::Abort);
    REQUIRE(PhaseOf(true, false, true, 0, 0, 0) == Phase::Abort);
    REQUIRE(PhaseOf(true, true, false, 0, 1000, 4000) == Phase::Abort);

    REQUIRE(PhaseOf(false, false, false, 0, 0, 0) == Phase::Start);
    REQUIRE(PhaseOf(false, true, false, 0, 1000, 4000) == Phase::Count);
    REQUIRE(PhaseOf(false, true, false, 0, 4999, 1) == Phase::Count);
    REQUIRE(PhaseOf(false, true, false, 0, 5000, 0) == Phase::Pull);
    // A countdown that never reached its end is dropped for a new one.
    REQUIRE(PhaseOf(false, true, false, 0, STALE_MS - 1, -24999) == Phase::Pull);
    REQUIRE(PhaseOf(false, true, false, 0, STALE_MS, -25000) == Phase::Start);
}

TEST_CASE("BotPrePull: the openers' window", "[bots][prepull]")
{
    REQUIRE_FALSE(OpenerWindow(0, 0, 1000));
    REQUIRE_FALSE(OpenerWindow(1000, 6800, 999));
    REQUIRE(OpenerWindow(1000, 6800, 1000));
    REQUIRE(OpenerWindow(1000, 6800, 8800));
    REQUIRE_FALSE(OpenerWindow(1000, 6800, 8801));
}

TEST_CASE("BotPrePull: the spots' bands and places", "[bots][prepull]")
{
    REQUIRE(SpotBackYd("tank") == 0.0f);
    REQUIRE(SpotBackYd("melee") == 2.5f);
    REQUIRE(SpotBackYd("ranged") == 6.0f);
    REQUIRE(SpotBackYd("healer") == 9.0f);

    // Alternating sides, 2 yd apart: 0, -2, 2, -4, 4.
    REQUIRE(SpotOffsetYd(0) == 0.0f);
    REQUIRE(SpotOffsetYd(1) == -2.0f);
    REQUIRE(SpotOffsetYd(2) == 2.0f);
    REQUIRE(SpotOffsetYd(3) == -4.0f);
    REQUIRE(SpotOffsetYd(4) == 4.0f);
}

TEST_CASE("BotPrePull: the countdown on a boss still unattackable ends when it can be attacked", "[bots][prepull]")
{
    REQUIRE(BotPrePull::AwaitsBoss(false, 25000, 5));
    REQUIRE_FALSE(BotPrePull::AwaitsBoss(false, 5000, 5));
    REQUIRE_FALSE(BotPrePull::AwaitsBoss(false, 0, 5));
    // A countdown under way is not held again.
    REQUIRE_FALSE(BotPrePull::AwaitsBoss(true, 25000, 5));
}

TEST_CASE("BotPrePull: the countdown waits for a member far away, bounded", "[bots][prepull]")
{
    REQUIRE(AwaitsMember(false, 230.0f, 0));
    REQUIRE(AwaitsMember(false, 230.0f, AWAY_WAIT_MS - 1));
    REQUIRE_FALSE(AwaitsMember(false, 230.0f, AWAY_WAIT_MS));
    REQUIRE_FALSE(AwaitsMember(false, AWAY_YD, 0));
    REQUIRE_FALSE(AwaitsMember(true, 230.0f, 0));
    // The wait starts again with every stretch it comes closer, and not for a few yards.
    REQUIRE(BotPrePull::ComesCloser(210.0f, 230.0f));
    REQUIRE_FALSE(BotPrePull::ComesCloser(215.0f, 230.0f));
    REQUIRE_FALSE(BotPrePull::ComesCloser(260.0f, 230.0f));
}

TEST_CASE("BotPrePull: a running keystone's countdown covers the openers and no more", "[Bots]")
{
    using namespace BotPrePull;
    REQUIRE(CountdownS(0) == COUNTDOWN_S);
    REQUIRE(CountdownS(20) == KEY_COUNTDOWN_S);
    REQUIRE(AwaitsBoss(false, 2001, CountdownS(20)));
    REQUIRE_FALSE(AwaitsBoss(false, 2000, CountdownS(20)));
    // From the countdown's start: Arcane Blast lands at the openers' moment, Pyroblast is due at once.
    uint32 const start = 100000, land = LandMs(start, CountdownS(20) * 1000, 800);
    REQUIRE_FALSE(OpenerDue(start, land, 2250));
    REQUIRE(OpenerDue(land - 2250, land, 2250));
    REQUIRE(OpenerDue(start, land, 4000));
}
