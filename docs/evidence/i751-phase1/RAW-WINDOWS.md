# i751-phase1 raw windows

Slice `i751`, binary `71148dfb34ef` (slice/i751), `Bot.Travel.Router = 1`. The raw logs are archived outside the tree:

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/Bots.log` | 8097d63ebedce2073f524825a9c09bb8 | the timestamped boot (Appender.Bots flags 19 in the slice conf): smokes (a), (b), (c) |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/Server.log` | be65c9becdf15cfb635209b926360db7 | the same boot: `travel bans: loaded 0`, `BotRouter: loaded ...` |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/DBErrors.log` | 417f22852a1c0ef678e3e8bea9af57c1 | the same boot: 0 lines naming `bot_travel` |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/Bots.log.2026-10-22_23-34-49` | 5ab1f0324dd4eb47a843be8e74f726a1 | earlier Router=1 boot (dirty build of the router path), no timestamps |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/Bots.log.2026-10-22_23-37-16` | 2aa5d9385066d91564488041d0b8544f | earlier Router=1 boot (71148dfb34ef), no timestamps |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751-phase1/travel-compiler-report.md` | 574b82149a1b10c0153100c954234c4b | `compile_travel.py --tdb tdb/TDB_full_world_1210.26091_2026_09_09.sql` report (per-kind counts) |

`smoke.check` is the acceptance file (`observe i751 check --since-boot`).
