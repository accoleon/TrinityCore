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
#include "HolyPaladinRules.h"

using namespace HolyPaladinRules;

TEST_CASE("Holy Bulwark's absorb is in tenths of a percent of maximum health", "[HolyPaladin]")
{
    REQUIRE(BulwarkShield(1000000, 150) == Catch::Approx(150000));
    REQUIRE(BulwarkShield(1000000, 0) == Catch::Approx(0));
}

TEST_CASE("Holy Bulwark's absorb grows with its ticks to its cap", "[HolyPaladin]")
{
    // a bearer of 964050 health: 165600 with the paladin's bonuses, three ticks later 223443
    double held = 165600;
    for (int tick = 0; tick < 3; ++tick)
        held = BulwarkGrown(held, 964050, 20, 30);
    REQUIRE(held == Catch::Approx(223443));
    for (int tick = 0; tick < 7; ++tick)
        held = BulwarkGrown(held, 964050, 20, 30);
    REQUIRE(held == Catch::Approx(289215));
    // one more bulwark keeps the cap, and a bearer whose maximum health fell keeps what it holds
    REQUIRE(BulwarkGrown(held, 964050, 150, 30) == Catch::Approx(289215));
    REQUIRE(BulwarkGrown(held, 500000, 20, 30) == Catch::Approx(289215));
}

TEST_CASE("Missing health runs from none to all", "[HolyPaladin]")
{
    REQUIRE(MissingHealth(100) == Catch::Approx(0));
    REQUIRE(MissingHealth(25) == Catch::Approx(0.75));
    REQUIRE(MissingHealth(120) == Catch::Approx(0));
}

TEST_CASE("Rising Sunlight follows the average health of the beacons' bearers", "[HolyPaladin]")
{
    REQUIRE(RisingSunlightPct(10, 100, 1) == Catch::Approx(10));
    REQUIRE(RisingSunlightPct(10, 150, 2) == Catch::Approx(7.5));
    REQUIRE(RisingSunlightPct(10, 0, 0) == Catch::Approx(0));
}

TEST_CASE("Glistening Radiance stops at its cap", "[HolyPaladin]")
{
    REQUIRE(GlisteningAbsorb(20000, 1000000, 6) == Catch::Approx(20000));
    REQUIRE(GlisteningAbsorb(80000, 1000000, 6) == Catch::Approx(60000));
}

TEST_CASE("Saved by the Light grows with the missing health", "[HolyPaladin]")
{
    REQUIRE(SavedByTheLight(1000, 100, 300) == Catch::Approx(1000));
    REQUIRE(SavedByTheLight(1000, 50, 300) == Catch::Approx(2500));
    REQUIRE(SavedByTheLight(1000, 0, 300) == Catch::Approx(4000));
}

TEST_CASE("Two beacons each receive less", "[HolyPaladin]")
{
    REQUIRE(TwoBeaconsPct(10, 30) == Catch::Approx(7));
    REQUIRE(TwoBeaconsPct(10, 0) == Catch::Approx(10));
}

TEST_CASE("Beacon of the Savior leaves a full bearer for a hurt ally", "[HolyPaladin]")
{
    REQUIRE(SaviorLeaves(100, 80));
    REQUIRE_FALSE(SaviorLeaves(100, 100));
    REQUIRE_FALSE(SaviorLeaves(95, 60));
}

TEST_CASE("Shared Resolve adds its part of the aura", "[HolyPaladin]")
{
    REQUIRE(SharedResolvePct(-3, 33) == Catch::Approx(-0.99));
}

TEST_CASE("Greater Judgment's shield grows with Infusion of Light and a critical strike", "[HolyPaladin]")
{
    REQUIRE(GreaterJudgmentShield(20000, 0, false) == Catch::Approx(20000));
    REQUIRE(GreaterJudgmentShield(20000, 350, false) == Catch::Approx(70000));
    REQUIRE(GreaterJudgmentShield(20000, 0, true) == Catch::Approx(40000));
    REQUIRE(GreaterJudgmentShield(20000, 350, true) == Catch::Approx(140000));
}

TEST_CASE("Consecration strikes faster with haste and never without a pause", "[HolyPaladin]")
{
    REQUIRE(ConsecrationPeriodMs(1000, 1.0) == 1000);
    REQUIRE(ConsecrationPeriodMs(1000, 0.75) == 750);
    REQUIRE(ConsecrationPeriodMs(1000, 0.0) == 100);
}

TEST_CASE("Righteous Judgment's Consecration strikes twice as it appears", "[HolyPaladin]")
{
    REQUIRE(ConsecrationStrikes(12000, ConsecrationPeriodMs(1000, 1.0)) == 14);
    REQUIRE(ConsecrationStrikes(12000, ConsecrationPeriodMs(1000, 0.8)) == 17);
    REQUIRE(ConsecrationStrikes(0, 1000) == 2);
}

TEST_CASE("An armament's second bearer", "[HolyPaladin]")
{
    // Holy Bulwark: the tank, cast or free; a tank that bears one comes after an ally without
    REQUIRE(ArmamentAllyRank(true, true, false, true, false) > ArmamentAllyRank(true, true, false, false, false));
    REQUIRE(ArmamentAllyRank(true, false, false, true, false) > ArmamentAllyRank(true, false, false, false, true));
    REQUIRE(ArmamentAllyRank(true, true, false, false, false) > ArmamentAllyRank(true, true, true, true, false));
    // Sacred Weapon cast on the paladin: a healer, a damage dealer, the tank
    REQUIRE(ArmamentAllyRank(false, true, false, false, true) > ArmamentAllyRank(false, true, false, false, false));
    REQUIRE(ArmamentAllyRank(false, true, false, false, false) > ArmamentAllyRank(false, true, false, true, false));
    REQUIRE(ArmamentAllyRank(false, true, false, true, false) > ArmamentAllyRank(false, true, true, false, true));
    // a free one: anyone without it
    REQUIRE(ArmamentAllyRank(false, false, false, true, false) == ArmamentAllyRank(false, false, false, false, false));
}

TEST_CASE("Divine Inspiration comes by the time fought, whatever number of targets a strike hits", "[HolyPaladin]")
{
    // A strike a second on one target and on fifteen at once: the attempts of the same moment add nothing.
    double one = 0.0, fifteen = 0.0;
    for (int sec = 0; sec < 60; ++sec)
    {
        one += TimedProcChance(DIVINE_INSPIRATION_PROTECTION, 1.0);
        fifteen += TimedProcChance(DIVINE_INSPIRATION_PROTECTION, 1.0);
        for (int target = 1; target < 15; ++target)
            fifteen += TimedProcChance(DIVINE_INSPIRATION_PROTECTION, 0.0);
    }
    REQUIRE(one == Catch::Approx(100.0 * DIVINE_INSPIRATION_PROTECTION));
    REQUIRE(fifteen == Catch::Approx(one));
    // A rest does not save up a certain one.
    REQUIRE(TimedProcChance(DIVINE_INSPIRATION_HOLY, 300.0) == Catch::Approx(45.0));
}
