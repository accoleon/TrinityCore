// Standalone (no Catch2) mirror of tests/game/BotPerf.cpp. Build + run: see run.sh.
#include "BotPerf.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace BotPerf;
static int fails = 0;
#define CHECK(c) do { bool ok_ = (c); std::printf("%s  %s\n", ok_ ? "PASS" : "FAIL", #c); if (!ok_) ++fails; } while (0)
int main()
{
    CHECK(Timer::BucketOf(0) == 0); CHECK(Timer::BucketOf(1999) == 0); CHECK(Timer::BucketOf(2000) == 1);
    CHECK(Timer::BucketOf(7999) == 2); CHECK(Timer::BucketOf(~0ull) == NBUCKETS - 1);
    { Timer t; for (int i = 0; i < 99; ++i) t.Record(3000); t.Record(100000); t.Acted.fetch_add(5);
      Snapshot s = t.Take();
      CHECK(s.Calls == 100); CHECK(s.Acted == 5); CHECK(s.TotalNs == 99 * 3000 + 100000); CHECK(s.MaxNs == 100000);
      CHECK(PercentileUpperUs(s, 0.50) == 4); CHECK(PercentileUpperUs(s, 0.99) == 4); CHECK(PercentileUpperUs(s, 1.0) == 100);
      Snapshot again = t.Take(); CHECK(again.Calls == 0); CHECK(PercentileUpperUs(again, 0.5) == 0); }
    { Snapshot st; st.Calls = 1; st.TotalNs = 5000; st.MaxNs = 5000;
      CHECK(PercentileUpperUs(st, 0.50) == 0); CHECK(PercentileUpperUs(st, 0.99) == 0); }
    { Timer o; o.Record(26000ull * 1000); Snapshot s = o.Take();
      CHECK(PercentileUpperUs(s, 0.50) == 26000); CHECK(PercentileUpperUs(s, 0.99) == 26000); }
    { Timer o; o.Record(3000000ull * 1000); Snapshot s = o.Take(); CHECK(PercentileUpperUs(s, 0.99) == 3000000); }
    { Timer o; o.Record(3000); o.Record(100000); Snapshot s = o.Take();
      CHECK(PercentileUpperUs(s, 0.50) == 4); CHECK(PercentileUpperUs(s, 0.99) == 100); }
    { auto& t = g_timers[static_cast<std::size_t>(Id::RouteLoad)]; t.Take();
      g_enabled.store(false); { Scope s(Id::RouteLoad); } CHECK(t.Take().Calls == 0);
      g_enabled.store(true); { Scope s(Id::RouteLoad); } CountActed(Id::RouteLoad);
      Snapshot on = t.Take(); CHECK(on.Calls == 1); CHECK(on.Acted == 1); g_enabled.store(false); }
    { Snapshot s; s.Calls = 4; s.Acted = 2; s.TotalNs = 8000; s.MaxNs = 5000; s.Hist[1] = 3; s.Hist[2] = 1;
      std::string got = FormatLine("quest_update_bot", 150, 60, 60.0, s);
      std::printf("%s\n", got.c_str());
      CHECK(got == "BOTPERF quest_update_bot bots=150 window_s=60 calls=4 acted=2 total_us=8 mean_us=2.000 p50_us=4 p95_us=5 p99_us=5 max_us=5 core_pct=0.0000"); }
    std::printf("%s (%d failure(s))\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails ? 1 : 0;
}
