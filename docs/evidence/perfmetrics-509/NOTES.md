# Item 509 - BotPerf permanent metrics facility (slice perfmetrics509)

## What shipped (tree-relative)
- `src/server/game/Bots/BotPerf.h/.cpp`: fixed `BotPerf::Id` enum -> static `g_timers` (relaxed atomics:
  calls, acted, total_ns, max_ns, log2-us histogram). RAII `BotPerf::Scope`, `Timed(id, fn)` helper for
  `if (QueryResult r = Timed(...))`, `CountActed`. `Update(online)` (world thread, called at the end of
  `BotMgr::Update`) re-reads config every 5 s, closes a window every `Bot.Perf.WindowSeconds`, logs one
  `BOTPERF` line per timer with calls on logger `bots.perf`, stores the lines (mutex only shared with `.bots perf`).
- Timers: quest_update_bot (+acted), bot_mgr_update, route_load (LoadRoute -> LoadRouteSteps), and
  sync_db_{phased_spawn_count,phased_spawn_phases,kill_credit,area_trigger,route_history,gameobject_spawns}
  (BotQuestMgr.cpp: GetPhasedSpawnInfo x2 ~3055/3065, kill credit ~3167, areatrigger ~3266, route history
  ~3545, gameobject spawns ~5586), cache_mutex_wait (the GetPhasedSpawnInfo cache mutex; cheap, so done).
  The other caches at those lines have no mutex of their own, so there is no wait timer for them.
- `.bots perf` (`BotCommands.cpp`, RBAC 1020 in `BotRbac.h`, auth migration
  `sql/updates/auth/master/2026_10_13_01_auth_bot_perf_command.sql`, row proven in `auth.rbac_permissions`).
- `Logger.bots.perf=3,Console Server` in `worldserver.conf.dist`.
- Unit test `tests/game/BotPerf.cpp` (Catch2, tag [botperf]): bucket/percentile maths, scope inert when off,
  exact line format. **NOT built or run**: the slice build does not build the `tests` target and Catch2 was
  not available for a standalone compile. Expectations were hand-computed. Please run the tests target at integration.

## Needs the orchestrator (outside the slice tree)
1. `configs/bots.d/bots.conf` (root): add the block in `bots.conf.block.txt` (this dir) before
   `Bot.AutoLogin.CoverCombinations` (keys default 0 / 60). Bot.* live only in that conf (no `.dist`), so the
   "both files" rule does not apply; `wow-bot-config where` reports 0 read sites because it scans the live
   tree, not the slice; the reads are `BotPerf.cpp` ReloadConfig.
2. Root `configs/worldserver.conf`: add `Logger.bots.perf=3,Console Bots Server` after `Logger.bots=2,Console Bots`
   (done in the slice's copy). Without it the line still works through the parent logger `bots` (Bots.log only).
3. `.omp/skills/wow-bot-commands/SKILL.md`: add
   > `.bots perf` - prints the last completed BotPerf window (one `BOTPERF <timer> ...` line per timer
   > with calls), or `Bot.Perf.Enable is 0`. Enable with `Bot.Perf.Enable = 1` (+ `Bot.Perf.WindowSeconds`,
   > 10..3600) in bots.conf then `.reload config`; lines also go to Bots.log/Server.log (`bots.perf`).

## Per-call overhead (microbenchmark, g++ -O2, 50M iterations, header only)
OFF 0.18-0.20 ns/scope (identical to the empty loop 0.18 ns); ON 42.1-42.4 ns/scope, single thread.

## Slice run (60 bots, `Bot.AutoLogin.Min/Max=60`)
- OFF: `.bots perf` -> `Bot.Perf.Enable is 0`; 185 s wait for `BOTPERF` in Bots.log timed out with 0 matches;
  `observe logs --grep BOTPERF --match count` = 0.
- ON (`Enable=1`, `WindowSeconds=10`, `reload config`): `.bots perf` printed the last window (bot_mgr_update,
  quest_update_bot, cache_mutex_wait lines). All BOTPERF lines: `botperf-all.txt`; stall candidates:
  `botperf-other-timers.txt`. Totals over the 3-minute run (sum of calls, max_us over windows):

| timer | calls | total_us | max_us |
|---|---|---|---|
| quest_update_bot | 956709 | 1702514 | 31326 |
| bot_mgr_update | 165055 | 957497 | 407 |
| cache_mutex_wait | 16744 | 606 | 2 |
| route_load | 1 | 1598 | 1598 |
| sync_db_kill_credit | 2 | 51868 | **26470** |
| sync_db_phased_spawn_count | 4 | 2211 | 781 |
| sync_db_phased_spawn_phases | 1 | 108 | 108 |
| sync_db_area_trigger | 0 | | |
| sync_db_route_history | 0 | | |
| sync_db_gameobject_spawns | 0 | | |

Stall lead: `sync_db_kill_credit` (BotQuestMgr.cpp ~3167: `SELECT entry FROM creature_template WHERE KillCredit1 = X OR
KillCredit2 = X`, un-indexed OR) took 25-26 ms on a map thread; the quest_update_bot max windows of 31/28/15 ms
are the same order. Not fixed, as instructed. area_trigger / route_history / gameobject_spawns sites were not
exercised in 3 minutes (the bots were at level 2 starter quests); their instrumentation is untested at runtime.

## Not verified
- Unit test not built (above). Mutex hot-path claim: the command copies the stored lines under `s_lastMutex`
  only; the timers themselves never lock. No contention measurement was taken.
- Compile warnings: the forced rebuild printed no `warning:` line from the touched files.
- window_s in the line is the configured window; core_pct uses the measured elapsed seconds.

## Round 2 (review fixes)
1. `ReloadConfig` reads both keys with `quiet=true` (optional keys): no `Missing name` every 5 s.
2. `PercentileUpperUs` ranks against the sum of the taken histogram buckets, not `Calls`; empty histogram -> 0.
3. Nearest rank: `target = max(1, ceil(p*N - 1e-9))`, N = histogram total.
4. Reported value = bucket upper bound capped at `max_us`; the saturated bucket 20 reports `max_us`
   itself (it has no upper bound), so a 3 s stall prints 3000000.

Hand-computed expectations (b(i) = [2^i, 2^(i+1)) us, upper 2^(i+1)):
- 99 x 3 us + 1 x 100 us: b1=99, b6=1, N=100, max=100. p50 rank 50 -> b1 -> 4; p99 rank 99 -> b1 -> 4;
  p100 rank 100 -> b6, min(128,100) = 100.
- Calls=1, empty histogram: N=0 -> 0 for every percentile.
- 26000 us: log2 -> 14, b14 upper 32768, min(32768, 26000) = 26000.
- 3 s = 3000000 us >= 2^20 -> b20 saturated -> max_us = 3000000.
- 3 us + 100 us: N=2; p50 rank ceil(1.0)=1 -> b1 -> 4; p99 rank ceil(1.98)=2 -> b6, min(128,100) = 100.
- Format case b1=3, b2=1, max 5 us: p50 rank 2 -> 4; p95 rank ceil(3.8)=4 -> b2, min(8,5)=5; p99 -> 5.

Tests: Catch2 is not vendored (a CMake-fetched package, none on the host), so the `tests` target cannot be built here.
`standalone/check.cpp` (plain asserts) mirrors every case in `tests/game/BotPerf.cpp` and compiles the real
`BotPerf.h`/`BotPerf.cpp` against stub headers (`standalone/stubs`); `sh docs/evidence/perfmetrics-509/standalone/run.sh`
-> `standalone/output.txt`: `ALL PASSED (0 failure(s))`. It also caught a real compile error (`std::min` type mismatch) before the slice build.
The Catch2 file itself is still not compiled.

Runs: keys removed from the slice bots.conf, 150 s: `Missing name.*Bot.Perf` count 0, BOTPERF 0, `.bots perf` ->
`Bot.Perf.Enable is 0`. ON (window 10 s, 18 windows): 56 BOTPERF lines, 0 with a percentile > max_us
(`botperf-round2-all.txt`, last window `botperf-round2-lastwindow.txt`). The sync_db_kill_credit site did not fire this run.
