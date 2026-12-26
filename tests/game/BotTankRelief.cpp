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

#include "BotHealerReach.h"
#include "BotTankRelief.h"

using namespace BotTankRelief;

TEST_CASE("Tank relief: asked by the projected loss of a tank in a pack, not by its health now", "[bottankrelief]")
{
    // Nine tenths of its health, but the pool and the swings take more than the healing gives.
    Facts const pool{ .NowPct = 90.0f, .RateLossPct = 160.0f, .DueLossPct = 130.0f, .DeferredPct = 60.0f, .HealPctPerSec = 22.0f, .Attackers = 13 };
    CHECK(AheadPct(pool) == Catch::Approx(40.0f));
    CHECK(Needs(pool));
    // Half health and a loss the healing answers.
    CHECK_FALSE(Needs({ .NowPct = 50.0f, .RateLossPct = 40.0f, .DueLossPct = 45.0f, .HealPctPerSec = 11.0f, .Attackers = 13 }));
    // The same loss from two creatures is no pack's.
    CHECK_FALSE(Needs({ .NowPct = 90.0f, .RateLossPct = 160.0f, .DueLossPct = 130.0f, .HealPctPerSec = 22.0f, .Attackers = 2 }));
    // Full health, and healing that keeps up with the pack.
    CHECK_FALSE(Needs({ .NowPct = 100.0f, .RateLossPct = 122.0f, .DueLossPct = 130.0f, .DeferredPct = 22.0f, .HealPctPerSec = 32.0f, .Attackers = 10 }));
    // One large heal is no rate.
    CHECK(Needs({ .NowPct = 60.0f, .RateLossPct = 130.0f, .DueLossPct = 130.0f, .HealPctPerSec = 80.0f, .Attackers = 9 }));
}

TEST_CASE("Tank relief: a loss only one of the two estimates sees is none; the pool's ticks are owed", "[bottankrelief]")
{
    // A shield has just ended: the hits due read as if all of them landed on its health.
    CHECK_FALSE(Needs({ .NowPct = 88.0f, .RateLossPct = 43.0f, .DueLossPct = 95.0f, .HealPctPerSec = 9.0f, .Attackers = 12 }));
    CHECK(Needs({ .NowPct = 88.0f, .RateLossPct = 98.0f, .DueLossPct = 95.0f, .HealPctPerSec = 2.0f, .Attackers = 12 }));
    CHECK(LossPct({ .RateLossPct = 20.0f, .DueLossPct = 90.0f, .DeferredPct = 70.0f }) == Catch::Approx(70.0f));
}

TEST_CASE("Tank relief: a stun of half the pack, a run of a tank that defers once nothing else is left", "[bottankrelief]")
{
    CHECK(StunRelieves(7, 13));
    CHECK_FALSE(StunRelieves(6, 13));
    CHECK_FALSE(StunRelieves(0, 0));
    uint32 const never = UINT32_MAX;
    CHECK(Runs(true, false, 0, false, never, never));
    CHECK_FALSE(Runs(false, false, 5000, false, never, never));
    // Its own defensives and an external have their moment first.
    CHECK_FALSE(Runs(true, true, 1400, false, never, never));
    CHECK(Runs(true, true, 1500, false, never, never));
    CHECK_FALSE(Runs(true, false, 0, true, never, never));
    CHECK_FALSE(Runs(true, false, 0, false, 3000, never));
    CHECK_FALSE(Runs(true, false, 0, false, never, 14999));
    CHECK(Runs(true, false, 0, false, 4000, 15000));
    CHECK(HealerStuns(82.0f));
    CHECK_FALSE(HealerStuns(55.0f));
}

TEST_CASE("Tank relief: the longest defensive of a tank that defers waits for a grave need", "[bottankrelief]")
{
    CHECK_FALSE(Grave(true, 85.0f, 24.0f));
    CHECK_FALSE(Grave(true, 41.0f, 24.0f));
    CHECK(Grave(true, 40.0f, 24.0f));
    CHECK_FALSE(Grave(true, 85.0f, -23.0f));
    CHECK_FALSE(Grave(true, 51.0f, 4.0f));
    CHECK(Grave(true, 50.0f, 4.0f));
    CHECK(Grave(false, 85.0f, 24.0f));
    // The swings count by what reaches the health of a tank that defers them, and whole once it is low.
    CHECK(CountsDeferred(true, 57.0f));
    CHECK_FALSE(CountsDeferred(true, 40.0f));
    CHECK_FALSE(CountsDeferred(false, 57.0f));
}

TEST_CASE("Tank relief: an attack is never held, a kept defensive waits while another answer covers", "[bottankrelief]")
{
    // Keg Smash of a tank with a shield ready, and a heal on it.
    CHECK_FALSE(Holds(false, false, true));
    CHECK_FALSE(Holds(false, true, true));
    CHECK(Holds(true, false, true));
    CHECK_FALSE(Holds(true, false, false));
    // The longest defensive before its moment.
    CHECK(Holds(true, true, false));
    // At the last moment nothing is held.
    CHECK_FALSE(Holds(true, true, true, true));
}

TEST_CASE("Tank relief: the run leads away from the pack and past no member at range", "[bottankrelief]")
{
    Point const tank{ 0.0f, 0.0f }, pack{ 3.0f, 0.0f }, healer{ -5.0f, 10.0f };
    std::vector<Point> const ends = RunEnds(tank, pack, healer);
    REQUIRE(ends.size() == std::size(RUN_YDS) * RUN_BEARINGS);
    CHECK(ends.front().first < -10.0f);
    CHECK(ThroughMembers(tank, { -22.0f, 0.0f }, { { -15.0f, 5.0f } }));
    CHECK_FALSE(ThroughMembers(tank, { -22.0f, 0.0f }, { { -15.0f, 9.0f } }));
    // Beyond the end it is measured from the end.
    CHECK_FALSE(ThroughMembers(tank, { -22.0f, 0.0f }, { { -31.0f, 0.0f } }));
}

TEST_CASE("Tank relief: never while the tank draws its gather or waits on the way", "[bottankrelief]")
{
    CHECK(Draws(true, true, false));
    // At the stand, and in a fight with no gather.
    CHECK_FALSE(Draws(true, true, true));
    CHECK_FALSE(Draws(true, false, false));
    CHECK_FALSE(Draws(false, false, false));
}

TEST_CASE("Tank relief: the healer follows a run out of its reach", "[bottankrelief]")
{
    using namespace BotHealerReach;
    float const healRange = 40.0f;
    float const stackYd = 20.0f;
    // A stand held at the stack is left once the run has ended.
    CHECK(StackLeaveYd(stackYd, healRange, true) < stackYd + RUN_YDS[2]);
    std::vector<Member> const hurt{ { .Yd = 10.0f, .HealthPct = 60.0f } };
    // It heals the others only while the tank is in its reach.
    CHECK(StandsOnTheWay(hurt, { .Yd = 25.0f, .HealthPct = 40.0f }, healRange, false, false));
    CHECK_FALSE(StandsOnTheWay(hurt, { .Yd = 42.0f, .HealthPct = 40.0f }, healRange, true, false));
    CHECK_FALSE(StandsToHeal({ { .Yd = 10.0f, .HealthPct = 60.0f }, { .Yd = 42.0f, .HealthPct = 40.0f } }, healRange, true));
}

TEST_CASE("Tank relief: Leg Sweep and Shadowfury stop casts and do not answer the tank's low health", "[bottankrelief]")
{
    CHECK_FALSE(TakesStun(SPELL_LEG_SWEEP));
    CHECK_FALSE(TakesStun(SPELL_SHADOWFURY));
    CHECK(TakesStun(192058));       // Capacitor Totem
    CHECK(TakesStun(179057));       // Chaos Nova
}

TEST_CASE("Tank relief: no plan keeps a tank's mitigation back", "[bottankrelief]")
{
    // Celestial Infusion: a shield that answers hits, its charge back after a minute and a half.
    CHECK(Mitigates(false, true, 90000));
    CHECK(Mitigates(false, true, 0));
    // A wall is mitigation while it is back soon; an attack never is.
    CHECK(Mitigates(true, false, SHORT_DEFENSIVE_MS));
    CHECK_FALSE(Mitigates(true, false, 120000));
    CHECK_FALSE(Mitigates(true, false, 0));
    CHECK_FALSE(Mitigates(false, false, 8000));
}
