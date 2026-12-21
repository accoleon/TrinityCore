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
#include "BotHealProjectMath.h"

using namespace BotHealProjectMath;
using Catch::Approx;

TEST_CASE("A creature inside its reach arrives at once; one walking in after its run, plus the victim's walk to its stand", "[BotHealProjectMath]")
{
    CHECK(ArrivalMs(4.0f, 5.0f, 7.0f, 3000) == 0);
    CHECK(ArrivalMs(5.0f, 5.0f, 7.0f, 0) == 0);
    // 14 yd of gap at 7 yd/s is 2 s
    CHECK(ArrivalMs(19.0f, 5.0f, 7.0f, 0) == 2000);
    // the tank still walks 1.5 s to its stand: the pack chasing it reaches it after that too
    CHECK(ArrivalMs(19.0f, 5.0f, 7.0f, 1500) == 3500);
    CHECK(ArrivalMs(19.0f, 5.0f, 0.0f, 0) == NEVER_MS);
}

TEST_CASE("Swings inside the look-ahead: the swings due from the attack timer in reach, the time left after the arrival walking in", "[BotHealProjectMath]")
{
    // in reach: the swing at the timer, then one per attack time
    CHECK(SwingsWithin(2500, 0, 2000, false) == Approx(2.0f));
    CHECK(SwingsWithin(2500, 600, 2000, false) == Approx(1.0f));
    CHECK(SwingsWithin(2500, 2400, 4000, false) == Approx(1.0f));
    CHECK(SwingsWithin(2500, 0, 1000, false) == Approx(3.0f));
    CHECK(SwingsWithin(2500, 2600, 2000, false) == Approx(0.0f));
    // walking in: (look-ahead - arrival) / attack time
    CHECK(SwingsWithin(6000, 2000, 2000, true) == Approx(2.0f));
    CHECK(SwingsWithin(2500, 2500, 2000, true) == Approx(0.0f));
    CHECK(SwingsWithin(2500, NEVER_MS, 2000, true) == Approx(0.0f));
}

TEST_CASE("Periodic ticks left inside the look-ahead stop at the aura's end", "[BotHealProjectMath]")
{
    // next tick in 500 ms, every 1 s, 10 s left: 500, 1500 inside 2.4 s; 2500 too inside 2.5 s
    CHECK(PeriodicTicksWithin(500, 1000, 10000, 2400) == 2);
    CHECK(PeriodicTicksWithin(500, 1000, 10000, 2500) == 3);
    // the aura ends at 1.2 s: only the 500 ms tick
    CHECK(PeriodicTicksWithin(500, 1000, 1200, 2500) == 1);
    // a permanent aura (Stagger's pool ticks every 500 ms)
    CHECK(PeriodicTicksWithin(0, 500, -1, 2500) == 5);
    CHECK(PeriodicTicksWithin(100, 0, 5000, 2500) == 0);
    // a ground effect's aura (no duration of its own) counts its next tick only
    CHECK(PeriodicTicksWithin(500, 1000, -1, 2500, true) == 1);
    CHECK(PeriodicTicksWithin(3000, 1000, -1, 2500, true) == 0);
}

TEST_CASE("Stagger ticks after a Purifying Brew count the pool it leaves", "[BotHealProjectMath]")
{
    // half of a pool of 10000 (above the 8% of 10000 maximum health): half left
    CHECK(PurifyLeft(10000.0, 50.0, 8.0, 10000.0) == Approx(0.5f));
    // a small pool: the 8% minimum (800) clears 800 of 1000
    CHECK(PurifyLeft(1000.0, 50.0, 8.0, 10000.0) == Approx(0.2f));
    // the minimum past the pool clears it all
    CHECK(PurifyLeft(500.0, 50.0, 8.0, 10000.0) == Approx(0.0f));
    CHECK(PurifyLeft(0.0, 50.0, 8.0, 10000.0) == Approx(1.0f));
    // Stagger ticks every 500 ms, next in 200 ms: 200, 700, 1200, 1700, 2200; purified at 600 ms leaves half of the last four
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 600, 0.5f) == Approx(3.0f));
    // purified at once: every tick at the share left
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 0, 0.5f) == Approx(2.5f));
    // no brew ready: the plain count
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 0, 1.0f) == Approx(float(PeriodicTicksWithin(200, 500, -1, 2500))));
}

TEST_CASE("The health share is the first of the school kind's window, its history, then both kinds, that holds enough", "[BotHealProjectMath]")
{
    std::pair<double, double> const thin[] = { { 30.0, 20.0 }, { 0.0, 0.0 } };
    CHECK(FirstShare(thin, 100.0) == Approx(1.0f));
    std::pair<double, double> const window[] = { { 200.0, 800.0 }, { 500.0, 500.0 } };
    CHECK(FirstShare(window, 100.0) == Approx(0.2f));
    // a thin window falls to the history
    std::pair<double, double> const history[] = { { 10.0, 40.0 }, { 300.0, 700.0 }, { 900.0, 100.0 } };
    CHECK(FirstShare(history, 100.0) == Approx(0.3f));
    std::pair<double, double> const absorbedAll[] = { { 0.0, 1000.0 } };
    CHECK(FirstShare(absorbedAll, 100.0) == Approx(0.0f));
}

TEST_CASE("The projected loss is the larger of the rate and the events on the health scale", "[BotHealProjectMath]")
{
    // the tank of a stacked pack: 200% physical at a 20% share, 40% magic at 35%, 8% of Stagger ticks due -> 62%, above the 56% rate
    CHECK(ProjectedLossPct(56.0f, 200.0f, 0.2f, 40.0f, 0.35f, 8.0f) == Approx(62.0f));
    // a member with nothing due keeps its rate
    CHECK(ProjectedLossPct(20.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) == Approx(20.0f));
    // a share out of range is clamped
    CHECK(ProjectedLossPct(0.0f, 50.0f, 1.5f, 0.0f, 1.0f, 0.0f) == Approx(50.0f));
}
