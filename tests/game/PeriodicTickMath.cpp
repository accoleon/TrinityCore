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
#include "PeriodicTickMath.h"

#include <vector>

using namespace PeriodicTickMath;
using Catch::Approx;

namespace
{
    /// The clock of Aura::UpdateOwner and AuraEffect::Update on one periodic effect.
    struct Clock
    {
        int32 Period = 0;
        int32 Duration = 0;
        int32 Timer = 0;
        std::vector<float> Ticks;

        void Run(uint32 diff)
        {
            int32 const before = Duration;
            if (Duration > 0)
                Duration = std::max(Duration - int32(diff), 0);
            if (Period <= 0)
                return;
            Timer += EffectiveDiff(before, diff);
            while (Timer >= Period)
            {
                Timer -= Period;
                Ticks.push_back(1.0f);
            }
            if (before > 0 && !Duration)
                if (float const share = TickShare(Timer, Period); share > 0.0f)
                {
                    Timer = 0;
                    Ticks.push_back(share);
                }
        }

        void RunFor(int32 ms, uint32 diff)
        {
            for (; ms > 0; ms -= int32(diff))
                Run(std::min(uint32(ms), diff));
        }

        void RunOut(uint32 diff)
        {
            while (Duration > 0)
                Run(diff);
        }

        float Total() const
        {
            float total = 0.0f;
            for (float tick : Ticks)
                total += tick;
            return total;
        }
    };
}

TEST_CASE("Without haste the last whole tick comes as the aura runs out and no partial tick follows", "[PeriodicTickMath]")
{
    CHECK(FullTicksLeft(0, 3000, 15000) == 5);
    CHECK(LastTickShare(0, 3000, 15000) == 0.0f);
    for (uint32 diff : { 1u, 50u, 133u, 400u, 20000u })
    {
        Clock clock{ .Period = 3000, .Duration = 15000 };
        clock.RunOut(diff);
        CHECK(clock.Ticks == std::vector<float>{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f });
    }
}

TEST_CASE("A hasted period leaves a last tick of the remaining share, whatever the update length", "[PeriodicTickMath]")
{
    // Rake 155722 at 1818 ms over 12 s: six whole ticks and 1092 ms
    CHECK(FullTicksLeft(0, 1818, 12000) == 6);
    CHECK(LastTickShare(0, 1818, 12000) == Approx(1092.0f / 1818.0f));
    for (uint32 diff : { 1u, 50u, 133u, 400u, 20000u })
    {
        Clock clock{ .Period = 1818, .Duration = 12000 };
        clock.RunOut(diff);
        REQUIRE(clock.Ticks.size() == 7);
        CHECK(clock.Ticks.back() == Approx(1092.0f / 1818.0f));
        CHECK(clock.Total() == Approx(12000.0f / 1818.0f));
    }
}

TEST_CASE("The rounding of a hasted period to whole milliseconds is no tick", "[PeriodicTickMath]")
{
    CHECK(LastTickShare(0, 2499, 15000) == 0.0f);
    CHECK(TickShare(24, 2499) == 0.0f);
    CHECK(TickShare(25, 2499) > 0.0f);
    CHECK(TickShare(2499, 2499) == 1.0f);
}

TEST_CASE("An aura shorter than its period deals its share once", "[PeriodicTickMath]")
{
    Clock clock{ .Period = 2000, .Duration = 500 };
    clock.RunOut(50);
    REQUIRE(clock.Ticks.size() == 1);
    CHECK(clock.Ticks[0] == Approx(0.25f));
}

TEST_CASE("An extra initial period ticks at once and the shares still add up", "[PeriodicTickMath]")
{
    CHECK(FullTicksLeft(1000, 1000, 4000) == 5);
    Clock clock{ .Period = 740, .Duration = 4000, .Timer = 740 };
    clock.RunOut(50);
    CHECK(clock.Total() == Approx(4000.0f / 740.0f + 1.0f));
}

TEST_CASE("A refresh that extends by the time left counts every tick of the kept period", "[PeriodicTickMath]")
{
    // late: 1000 of 12000 ms left, all of it kept
    CHECK(PandemicDuration(12000, 1000) == 13000);
    // early: no more than 30 %
    CHECK(PandemicDuration(12000, 9000) == 15600);
    CHECK(PandemicDuration(12000, 0) == 12000);
    CHECK(PandemicDuration(12000, -1) == 12000);
    CHECK(PandemicDuration(-1, 5000) == -1);

    for (int32 at : { 1500, 11000 })
    {
        Clock clock{ .Period = 2000, .Duration = 12000 };
        clock.RunFor(at, 50);
        clock.Duration = PandemicDuration(12000, clock.Duration);
        int32 const left = clock.Duration;
        // the carried part of the period is a tick a plain duration / period does not count
        CHECK(FullTicksLeft(clock.Timer, 2000, left) == uint32((left + clock.Timer) / 2000));
        clock.RunOut(50);
        CHECK(clock.Total() == Approx(float(at + left) / 2000.0f));
    }
}

TEST_CASE("A refresh from the next tick deals that tick and a full application after it", "[PeriodicTickMath]")
{
    // Frantic Frenzy 1244079: 4800 ms from the tick after the refresh
    Clock clock{ .Period = 1097, .Duration = 4800 };
    clock.RunFor(400, 50);
    clock.Duration = 4800 + clock.Period - clock.Timer;
    clock.RunOut(50);
    CHECK(clock.Total() == Approx(1.0f + 4800.0f / 1097.0f));
}

TEST_CASE("A stacking aura's refresh keeps the period and restarts the duration", "[PeriodicTickMath]")
{
    // Toxic Spores 1234846: refreshed 1100 ms into a period
    Clock clock{ .Period = 2000, .Duration = 12000 };
    clock.RunFor(3100, 50);
    clock.Duration = 12000;
    clock.RunOut(50);
    CHECK(clock.Total() == Approx(15100.0f / 2000.0f));
    CHECK(clock.Ticks.back() == Approx(0.55f));
}

TEST_CASE("A permanent aura and an effect without a period have no last tick", "[PeriodicTickMath]")
{
    CHECK(EffectiveDiff(-1, 400) == 400);
    CHECK(EffectiveDiff(0, 400) == 0);
    CHECK(FullTicksLeft(300, 1000, -1) == 0);
    CHECK(LastTickShare(300, 1000, -1) == 0.0f);
    CHECK(FullTicksLeft(300, 0, 5000) == 0);
    CHECK(LastTickShare(300, 0, 5000) == 0.0f);
    CHECK(TickShare(300, 0) == 0.0f);

    Clock permanent{ .Period = 1000, .Duration = -1 };
    permanent.RunFor(3500, 50);
    CHECK(permanent.Ticks.size() == 3);
}

TEST_CASE("A haste-affected duration keeps the unhasted tick count at the logged lengths", "[PeriodicTickMath]")
{
    // Bladestorm 446035 with three Imminent Demise stacks in the logs of one +24 run: the distance of two strikes and the time from
    // the aura's application to its removal. The script's unhasted period is 6000 / 9.
    struct Logged { int32 Distance; int32 Length; };
    for (Logged const& cast : { Logged{ 328, 2954 }, { 384, 3451 }, { 449, 4042 }, { 464, 4182 }, { 490, 4428 }, { 497, 4468 },
        { 505, 4539 }, { 506, 4551 }, { 510, 4593 }, { 512, 4606 }, { 518, 4659 } })
    {
        int32 const duration = HastedDuration(6000, 666, cast.Distance);
        CHECK(duration == Approx(cast.Length).margin(20));
        CHECK(FullTicksLeft(0, cast.Distance, duration) == 9);
    }

    // Spinning Crane Kick 322729 and 101546: from the first of four hits to the last
    for (Logged const& cast : { Logged{ 227, 681 }, { 324, 974 }, { 344, 1016 }, { 378, 1142 }, { 408, 1212 }, { 469, 1410 }, { 623, 1873 } })
    {
        CHECK(HastedDuration(1500, 500, cast.Distance) == Approx(cast.Length).margin(20));
        CHECK(FullTicksLeft(0, cast.Distance, HastedDuration(1500, 500, cast.Distance)) == 3);
    }

    // Blizzard 1248829: 13 hits, 581 ms apart, over a 12 s spell of 1 s periods
    CHECK(HastedDuration(12000, 1000, 581) == Approx(6974).margin(20));
}

TEST_CASE("Haste changes no tick count of a haste-affected duration and leaves no partial tick", "[PeriodicTickMath]")
{
    for (int32 period : { 150, 500, 666, 750, 857, 1000, 2000, 3000 })
        for (int32 ticks : { 1, 4, 6, 9, 20 })
            for (int32 haste = 0; haste <= 150; ++haste)
            {
                int32 const hasted = int32(float(period) * (100.0f / float(100 + haste)));
                int32 const duration = HastedDuration(period * ticks, period, hasted);
                REQUIRE(duration == hasted * ticks);
                REQUIRE(FullTicksLeft(0, hasted, duration) == uint32(ticks));
                REQUIRE(LastTickShare(0, hasted, duration) == 0.0f);
            }

    // a duration of 5.5 periods keeps its half tick
    CHECK(LastTickShare(0, 800, HastedDuration(5500, 1000, 800)) == Approx(0.5f));
}

TEST_CASE("A haste-affected duration under a slow, and without a usable period", "[PeriodicTickMath]")
{
    CHECK(HastedDuration(6000, 1000, 1250) == 7500);
    CHECK(HastedDuration(6000, 1000, 1000) == 6000);
    CHECK(HastedDuration(-1, 1000, 800) == -1);
    CHECK(HastedDuration(0, 1000, 800) == 0);
    CHECK(HastedDuration(6000, 0, 800) == 6000);
    CHECK(HastedDuration(6000, 1000, 0) == 6000);
}
