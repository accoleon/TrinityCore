# Item 1876: LFG lock scan per dungeon (slice i1876a)

Base: slice/i1869a 041f3fba97 (BotPerf timers). Fix: `LFGMgr::GetDungeonLock(guid, dungeonId)` evaluates one dungeon with
the same function (`GetDungeonLockStatus`) `GetLockedDungeons` calls per dungeon; `BotLfgMgr::QueuePartyFor`, the
post-era-move re-reads and `PlanFill` (lazy per candidate and dungeon) use it.

Harness (as docs/evidence/i1869/baseline.md): `Bot.Dungeon.QueueWithoutPlayer = 1`, `DungeonId = "2362 2361 1193 1206"`,
`PartiesPerDungeon = 5`, `Bot.AutoLogin.Min/Max = 300`, `baseline-500.stage` (100 level 40 finder bots + 50 idle level 9);
no questing-mixed/raid stages (median 303-328 bots online, baseline 453). Warm-up 10 min after boot, window 15 min.
Before = base files (run_id 5), after = patched (run_id 4); both in the archived telemetry database.

- before-botperf.tsv / after-botperf.tsv: `botperf_summary.py` output over the window.
- before-parties.txt / after-parties.txt / first-2min-parties.txt: `parties-query.sh` (groups that entered a dungeon).
- parity.txt: GetLockedDungeons entry vs GetDungeonLock for every online bot x every loaded finder dungeon id: 0 mismatches.
