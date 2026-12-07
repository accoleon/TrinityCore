# Item 603 raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i603/` (paths relative to the root repo).

| file | md5 | what |
|---|---|---|
| `Server.evidence-boot-start.log` | 84889be7229a3c7de09b71d73df2a4d8 | the evidence boot's start (rev 234369848422 `ready...` at line 16087), up to the `reload config` that turned the pool on (the reload rolls the log) |
| `Server.evidence-boot.log` | 145d25e58b7ab3f5f109884d81ef8603 | the same boot after the reload: line 19605 Nek'zali (259927) spawned, encounter 0 NOT_STARTED; line 23846 `encounter 0 (DungeonEncounter 3470) NOT_STARTED -> IN_PROGRESS` |
| `bots-events.sqlite` | a428f21cbb7f4e22bee795684299e050 | the slice's bot event log (`sqlite3 .backup`); `telemetry.sql` here reads it, `telemetry.out` is its output |
| `Server.run1-before-anchor.log` | 02aeab43f6e59e7d2244b3df42dbf4af | the first run (rev e51c66d8fd71, before the kill-order spawn anchor): line 40141 IN_PROGRESS, reached only because Nek'zali aggroed onto Isaac as an add after the guide's kill order had given up |
