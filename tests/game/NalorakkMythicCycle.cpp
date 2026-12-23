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

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/nalorakk_mythic_cycle.h"
#include <cstdlib>
#include <vector>

using namespace NalorakkMythicCycle;

TEST_CASE("Nalorakk Mythic cycle: the retail cast order and spacing", "[NalorakkMythicCycle]")
{
    // Warcraft Logs Mythic+ run 26582959, cast starts from the pull: Maul 5.2, Onslaught 13.3, Slam 23.3, Maul 30.3,
    // Onslaught 38.2, Slam 48.3, Fury 54.3, Maul 70.3, Onslaught 78.3, Slam 88.3, Maul 95.3, Onslaught 103.3,
    // Slam 113.3, Fury 119.3.
    struct Retail { Cast What; int64 Ms; };
    std::vector<Retail> const retail = {
        { Cast::EchoingMaul, 5200 }, { Cast::OverwhelmingOnslaught, 13300 }, { Cast::ForcefulSlam, 23300 },
        { Cast::EchoingMaul, 30300 }, { Cast::OverwhelmingOnslaught, 38200 }, { Cast::ForcefulSlam, 48300 },
        { Cast::FuryOfTheWarGod, 54300 }, { Cast::EchoingMaul, 70300 }, { Cast::OverwhelmingOnslaught, 78300 },
        { Cast::ForcefulSlam, 88300 }, { Cast::EchoingMaul, 95300 }, { Cast::OverwhelmingOnslaught, 103300 },
        { Cast::ForcefulSlam, 113300 }, { Cast::FuryOfTheWarGod, 119300 } };

    for (uint32 i = 0; i < retail.size(); ++i)
    {
        INFO("cast " << i);
        REQUIRE(CastAt(i) == retail[i].What);
        // Absolute: within 0.5 s of the run.
        REQUIRE(std::abs(DueAt(i).count() - retail[i].Ms) <= 500);
        // Every gap within 0.2 s of the run's.
        if (i > 0)
            REQUIRE(std::abs((DueAt(i) - DueAt(i - 1)).count() - (retail[i].Ms - retail[i - 1].Ms)) <= 200);
    }
}

TEST_CASE("Nalorakk Mythic cycle: 65 s period, no Forceful Roar", "[NalorakkMythicCycle]")
{
    for (uint32 i = 0; i < 50; ++i)
        REQUIRE(DueAt(i + StepsPerCycle) - DueAt(i) == 65000ms);
    // Strictly increasing, and Onslaught's 7 s cast plus 3 s of hits fit before the Slam.
    for (uint32 i = 1; i < 50; ++i)
        REQUIRE(DueAt(i) > DueAt(i - 1));
    for (uint32 i = 0; i < 50; ++i)
        if (CastAt(i) == Cast::OverwhelmingOnslaught)
            REQUIRE(DueAt(i + 1) - DueAt(i) >= 10000ms);
    uint32 furies = 0;
    for (uint32 i = 0; i < StepsPerCycle * 3; ++i)
        furies += CastAt(i) == Cast::FuryOfTheWarGod;
    REQUIRE(furies == 3);
}

TEST_CASE("Nalorakk Mythic cycle: the energy bar is full at Fury", "[NalorakkMythicCycle]")
{
    for (uint32 cycle = 0; cycle < 4; ++cycle)
    {
        Milliseconds const fury = DueAt(cycle * StepsPerCycle + StepsPerCycle - 1);
        REQUIRE(EnergyAt(fury - 1ms) == 99);
        REQUIRE(EnergyAt(fury) == 0);
        REQUIRE(EnergyAt(fury + 32500ms) == 50);
    }
    // The pull starts part-filled: the first Fury is 54 s in, 11 s short of a full cycle.
    REQUIRE(EnergyAt(0ms) == 16);
    // Monotonic between Furies.
    int32 last = EnergyAt(DueAt(StepsPerCycle - 1));
    for (Milliseconds t = DueAt(StepsPerCycle - 1) + 100ms; t < DueAt(2 * StepsPerCycle - 1); t += 100ms)
    {
        int32 const e = EnergyAt(t);
        REQUIRE(e >= last);
        last = e;
    }
}

TEST_CASE("Nalorakk Mythic cycle: the Onslaught hits still to come", "[NalorakkMythicCycle]")
{
    // The aura is up: three hits, the first a second later.
    REQUIRE(OnslaughtHitsLeft(3000ms).Count == OnslaughtHits);
    REQUIRE(OnslaughtHitsLeft(3000ms).Next == 1000ms);
    REQUIRE(OnslaughtHitsLeft(2400ms).Count == 3);
    REQUIRE(OnslaughtHitsLeft(2400ms).Next == 400ms);
    REQUIRE(OnslaughtHitsLeft(2000ms).Count == 2);
    REQUIRE(OnslaughtHitsLeft(1ms).Count == 1);
    REQUIRE(OnslaughtHitsLeft(1ms).Next == 1ms);
    REQUIRE(OnslaughtHitsLeft(0ms).Count == 0);
}

TEST_CASE("Nalorakk Mythic cycle: the barrier covers the members on Zul'jarra and just before her", "[NalorakkMythicCycle]")
{
    // Nalorakk at the origin, Zul'jarra 10 yd east of him.
    auto const covered = [](float past, float aside) { return IsCovered(0.0f, 0.0f, 10.0f, 0.0f, 10.0f + past, aside); };
    REQUIRE(covered(0.0f, 0.0f));
    REQUIRE(covered(-2.9f, 0.8f));
    REQUIRE(covered(-1.4f, -1.9f));
    REQUIRE(covered(0.1f, 5.7f));
    REQUIRE(covered(8.0f, 3.0f));
    REQUIRE_FALSE(covered(-3.8f, 0.1f));
    REQUIRE_FALSE(covered(-0.6f, 9.1f));
    REQUIRE_FALSE(covered(1.7f, 23.4f));
    REQUIRE_FALSE(covered(21.0f, 0.0f));
}

TEST_CASE("Nalorakk Mythic cycle: Echoing Maul strikes by the member's centre", "[NalorakkMythicCycle]")
{
    REQUIRE(MaulStrikes(0.0f));
    REQUIRE(MaulStrikes(8.0f));
    // Inside the radius plus a player's 1.5 yd of combat reach, and not struck.
    REQUIRE_FALSE(MaulStrikes(8.8f));
}

TEST_CASE("Nalorakk Mythic cycle: Zul'jarra lands on the tank's floor", "[NalorakkMythicCycle]")
{
    REQUIRE(BarrierLandingZ(-23.4f, -23.2f) == -23.2f);
    REQUIRE(BarrierLandingZ(-23.4f, -25.0f) == -25.0f);
    // A surface far above or below the arena.
    REQUIRE(BarrierLandingZ(-23.4f, -65.0f) == -23.4f);
    REQUIRE(BarrierLandingZ(-23.4f, 18.2f) == -23.4f);
    // No ground found at all.
    REQUIRE(BarrierLandingZ(-23.4f, -200000.0f) == -23.4f);
}

TEST_CASE("Nalorakk Mythic cycle: an Onslaught without a barrier is announced at its full damage", "[NalorakkMythicCycle]")
{
    REQUIRE(BarrierComes(true, true, 9000ms));
    REQUIRE(BarrierComes(false, true, 400ms));
    REQUIRE_FALSE(BarrierComes(false, true, 4000ms));
    REQUIRE_FALSE(BarrierComes(false, false, 0ms));
}
