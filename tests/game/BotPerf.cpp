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

TEST_CASE("BotPerf line format", "[botperf]")
{
    Snapshot s;
    s.Calls = 4;
    s.Acted = 2;
    s.TotalNs = 8000;
    s.MaxNs = 5000;
    s.Hist[1] = 3;
    s.Hist[2] = 1;
    // N=4 (b1:3, b2:1), max_us 5: p50 -> rank 2 -> b1 -> 4; p95 -> ceil(3.8) = 4 -> b2, upper 8 capped
    // at 5; p99 -> 4 -> 5. mean = 8 us / 4 = 2.000; core_pct = 8 / 60e6 * 100 = 0.0000133 -> 0.0000.
    CHECK(FormatLine("quest_update_bot", 150, 60, 60.0, s) ==
        "BOTPERF quest_update_bot bots=150 window_s=60 calls=4 acted=2 total_us=8 mean_us=2.000 "
        "p50_us=4 p95_us=5 p99_us=5 max_us=5 core_pct=0.0000");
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

TEST_CASE("BotPerf stall line", "[botperf]")
{
    ThreadUse use;
    use.CpuNs = 40'000'000;
    use.QueuedNs = 1'100'000'000;
    use.Waits = 3;
    use.Preempted = 17;
    CHECK(FormatStall("map_update", 0, 5'000'000'000, 1'200'000'000, use, { { "players", 999'999 }, { "transports", 1'150'000'000 } }) ==
        "BOTPERF_STALL map_update map=0 end_ms=5000 wall_ms=1200 cpu_ms=40 queued_ms=1100 waits=3 preempted=17 transports=1150");
    CHECK(FormatStall("world_tick", -1, 1'000'000, 150'000'000, ThreadUse(), {}) ==
        "BOTPERF_STALL world_tick end_ms=1 wall_ms=150 cpu_ms=0 queued_ms=0 waits=0 preempted=0");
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

TEST_CASE("BotPerf stall line names the longest timers of the span", "[botperf]")
{
    CHECK(FormatStall("map_update", 1, 5'000'000'000, 560'000'000, ThreadUse(), { { "players", 558'000'000 } },
        { { "gear_update_bot", 21'000'000 }, { "ai_update", 540'000'000 }, { "quest_resolve_coord", 511'000'000 } }) ==
        "BOTPERF_STALL map_update map=1 end_ms=5000 wall_ms=560 cpu_ms=0 queued_ms=0 waits=0 preempted=0 players=558 "
        "longest=ai_update:540,quest_resolve_coord:511,gear_update_bot:21");
}

TEST_CASE("BotPerf map line lists the longest map updates and the threads that ran them", "[botperf]")
{
    CHECK(FormatMapRuns(9'000'000'000, 255'000'000, {
        { 1, 0, 0, 40'000'000, 7 }, { 2825, 4, 1'000'000, 130'000'000, 8 }, { 2825, 5, 131'000'000, 120'000'000, 8 }, { 0, 0, 2'000'000, 500'000, 7 } }) ==
        "BOTPERF_MAPS end_ms=9000 wall_ms=255 maps=4 threads=2 sum_ms=290 2825:4@1=130 2825:5@131=120 1:0@0=40");
}
