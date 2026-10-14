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
