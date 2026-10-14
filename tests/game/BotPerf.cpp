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
    CHECK(PercentileUpperUs(s, 0.50) == 4);
    CHECK(PercentileUpperUs(s, 0.99) == 4);
    CHECK(PercentileUpperUs(s, 1.0) == 128);

    Snapshot const again = t.Take();         // Take resets
    CHECK(again.Calls == 0);
    CHECK(PercentileUpperUs(again, 0.5) == 0);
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
    CHECK(FormatLine("quest_update_bot", 150, 60, 60.0, s) ==
        "BOTPERF quest_update_bot bots=150 window_s=60 calls=4 acted=2 total_us=8 mean_us=2.000 "
        "p50_us=4 p95_us=8 p99_us=8 max_us=5 core_pct=0.0000");
}
