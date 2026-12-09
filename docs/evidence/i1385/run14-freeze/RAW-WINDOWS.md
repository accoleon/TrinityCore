# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run14-freeze/`

| file | md5 | what |
|---|---|---|
| Server.log | 482a3ec40c838c3af1801d2eba89ed55 | slice i1385v2: the first boot on the seeded host binary (Server.log.2026-12-09_08-04-16) followed by the boot on code 79aeb899f0 (Ula'tek rooted): attempt 1 The Coiled Altar kill 415.6 s and Ula'tek kill 511.7 s (instance 1); attempt 2 The Coiled Altar wipes 917.2 s (instance 2) and 836.0 s (instance 3); a fifth Coiled Altar pull (instance 4) still running at copy time |
| bots-events.sqlite | 72072d5175aaaf2741b0c411a334ca0c | `sqlite3 -readonly ... .backup` of the same boot: encounters 1-4 |

Run 13's raw files that the trace reads (`run13-trace.txt`) stay in
`stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run13-hunter/` (md5s in `../run13-hunter/RAW-WINDOWS.md`).

Staging: `run14.stage` is run 13's `run13.stage` unchanged (`stage.out`: the same 8 off-hand `.bots give` lines fail with
inventory result 13/20/51). Slice conf: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3319"`, `Bot.AutoLogin.Max = 30`.
Slice i1385v (same branch commits) was stopped by the agent-exit hold during its first Coiled Altar pull; its restart
resumed the raid group into a re-created difficulty 14 instance (full route, Nek'zali), so the run moved to the fresh
slice i1385v2 from slice/i1385v.
