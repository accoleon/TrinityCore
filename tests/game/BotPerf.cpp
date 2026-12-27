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
#include "BotPerf.h"
#include <thread>

using namespace BotPerf;

TEST_CASE("BotPerf bucket and percentile maths", "[botperf]")
{
    CHECK(Timer::BucketOf(0) == 0);
    CHECK(Timer::BucketOf(1999) == 0);       // 1 us
    CHECK(Timer::BucketOf(2000) == 1);       // 2 us
    CHECK(Timer::BucketOf(7999) == 2);       // 7 us -> [4,8)
    CHECK(Timer::BucketOf(~0ull) == NBUCKETS - 1);

    Timer t;
    for (int i = 0; i < 99; ++i)
        t.Record(3000);                      // 3 us -> bucket 1, upper bound 4
    t.Record(100000);                        // 100 us -> bucket 6, upper bound 128
    t.Acted.fetch_add(5);
    Snapshot const s = t.Take();
    CHECK(s.Calls == 100);
    CHECK(s.Acted == 5);
    CHECK(s.TotalNs == 99 * 3000 + 100000);
    CHECK(s.MaxNs == 100000);
    // Histogram {b1:99, b6:1}, N=100, max_us=100. Nearest rank ceil(p*N): p50 -> 50, p99 -> 99 (both
    // inside b1, upper bound 4); p100 -> 100 (b6, upper bound 128 capped at max_us 100).
    CHECK(PercentileUpperUs(s, 0.50) == 4);
    CHECK(PercentileUpperUs(s, 0.99) == 4);
    CHECK(PercentileUpperUs(s, 1.0) == 100);

    Snapshot const again = t.Take();         // Take resets
    CHECK(again.Calls == 0);
    CHECK(PercentileUpperUs(again, 0.5) == 0);
}

TEST_CASE("BotPerf percentile edge cases", "[botperf]")
{
    // Calls=1 but the histogram write was lost to a Take() straddle: no rank to report -> 0.
    Snapshot straddle;
    straddle.Calls = 1;
    straddle.TotalNs = 5000;
    straddle.MaxNs = 5000;
    CHECK(PercentileUpperUs(straddle, 0.50) == 0);
    CHECK(PercentileUpperUs(straddle, 0.99) == 0);

    // One 26000 us call: 26000 -> floor(log2) = 14 -> bucket 14 [16384, 32768), upper 32768,
    // capped at max_us 26000.
    Timer one;
    one.Record(26000ull * 1000);
    Snapshot const s26 = one.Take();
    CHECK(PercentileUpperUs(s26, 0.50) == 26000);
    CHECK(PercentileUpperUs(s26, 0.99) == 26000);

    // One 3 s call lands in the saturated bucket 20 (>= 2^20 us): reports max_us, not 2^20.
    Timer slow;
    slow.Record(3000000ull * 1000);
    Snapshot const s3 = slow.Take();
    CHECK(PercentileUpperUs(s3, 0.99) == 3000000);

    // Two calls (3 us -> b1, 100 us -> b6), max_us 100. p50: ceil(1.0) = 1 -> b1 -> 4.
    // p99: ceil(1.98) = 2 -> b6, upper 128 capped at 100: the slower call.
    Timer two;
    two.Record(3000);
    two.Record(100000);
    Snapshot const s2 = two.Take();
    CHECK(PercentileUpperUs(s2, 0.50) == 4);
    CHECK(PercentileUpperUs(s2, 0.99) == 100);
}

TEST_CASE("BotPerf scope is inert while disabled and records while enabled", "[botperf]")
{
    auto& timer = g_timers[static_cast<std::size_t>(Id::RouteLoad)];
    timer.Take();

    g_enabled.store(false);
    { Scope const s(Id::RouteLoad); }
    CHECK(timer.Take().Calls == 0);

    g_enabled.store(true);
    { Scope const s(Id::RouteLoad); }
    CountActed(Id::RouteLoad);
    Snapshot const on = timer.Take();
    CHECK(on.Calls == 1);
    CHECK(on.Acted == 1);
    g_enabled.store(false);
}

TEST_CASE("BotPerf per-map timers", "[botperf]")
{
    MapSlotTable table;
    CHECK(table.Slot(0) == 0);
    CHECK(table.Slot(1) == 1);
    CHECK(table.Slot(0) == 0);               // a claimed id keeps its slot
    for (uint32_t id = 100; id < 100 + MAP_SLOTS - 2; ++id)
        table.Slot(id);
    CHECK(table.Slot(9999) == MAP_SLOTS);    // table full: the caller uses MapUpdateOther
    CHECK(table.Slot(1) == 1);

    // Instance kinds pool whatever the map id.
    CHECK(&MapTimer(33, 1) == &MapTimer(34, 1));
    CHECK(&MapTimer(33, 1) == &g_timers[static_cast<std::size_t>(Id::MapUpdateDungeon)]);
    CHECK(&MapTimer(1, 2) == &g_timers[static_cast<std::size_t>(Id::MapUpdateRaid)]);
    CHECK(&MapTimer(1, 3) == &g_timers[static_cast<std::size_t>(Id::MapUpdateScenario)]);
    CHECK(&MapTimer(1, 4) == &g_timers[static_cast<std::size_t>(Id::MapUpdateBattleground)]);
    CHECK(std::string(Name(Id::WorldTick)) == "world_tick");
}

TEST_CASE("BotPerf thread use counts work, not sleep", "[botperf]")
{
    ThreadUse const before = CurrentThreadUse();
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    ThreadUse const slept = CurrentThreadUse();
    CHECK(slept.CpuNs - before.CpuNs < 20'000'000);
#ifdef __linux__
    CHECK(slept.Waits > before.Waits);
#endif
}

TEST_CASE("BotPerf samples a long span's stack at once, then every interval", "[botperf]")
{
    CHECK_FALSE(StackDue(STACK_AFTER_NS - 1, 0));
    CHECK(StackDue(STACK_AFTER_NS, 0));
    CHECK_FALSE(StackDue(STACK_AFTER_NS + 50'000'000, 50'000'000));
    CHECK(StackDue(STACK_AFTER_NS + STACK_EVERY_NS, STACK_EVERY_NS));
}
