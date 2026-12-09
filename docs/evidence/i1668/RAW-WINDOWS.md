# Raw windows of item 1668 (trait-taught talent spells unlearned by the legacy Talent.db2 tier check; slice i1668)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1668/`.

| file | md5 | lines | bytes | what |
|---|---|---|---|---|
| Server.log.2026-12-09_23-31-38 | daaac2764c6490a0783531a390782ca8 | 16172 | 2946850 | before: binary e877d9ef0ae0+ with the temporary DIAG1668 lines; trace-elemental.stage staged twice; 'DIAG1668 RemoveTalent player Argylltr talent 22153 tier 6 spell 191634 trait-held' and talent 21675 spell 114050 |
| Bots.log.2026-12-09_23-31-38 | 01839758b1d041eebf0d40eb2e2e324f | 99 | 20215 | before: the same boot's bot log (the trace-elemental.stage L7/L8 combat timeouts at the re-stage) |
| Server.log.2026-12-09_23-33-00 | baf578fa2385c0bd5d5a3482580b288b | 16106 | 2943161 | after: binary 280fbc2c6ca1, after.stage and wing1-tq.stage staged, up to the reload config |
| Bots.log.2026-12-09_23-33-00 | f706bc3762b4caf9838a895e8bb63b80 | 70 | 14658 | after: the same window's bot log |
| Server.log.2026-12-09_23-46-29 | c7251d0c089ca2c27b5fbdd59e9e0e10 | 30190 | 3748260 | after: 280fbc2c6ca1 from the reload config to the restart: raid finder wing 3316, the Nek'zali pull (encounter 1, wipe 588.4 s), relog, re-stage, spec swap |
| Bots.log.2026-12-09_23-46-29 | 2e6368309782a7ab010dd7af9742187c | 3109 | 743319 | after: the same window's bot log |
| after-restart-Server.log | 610ba65ea298ab499b5b31bc86bc244e | 36297 | 5641240 | after: the boot after the worldserver restart (280fbc2c6ca1) |
| after-restart-Bots.log | 699d5ee0fdb79f38eb82da937f2db949 | 39 | 8173 | after: the same boot's bot log |
| bots-events.sqlite | 447986e969ccc036556ef35979962954 | 112124 | 67772416 | every boot's bot events (spec, talent, combat rows; encounter 1) |
| pull-encounter-1-argylltq-full.txt | 748c26273cd15ecbf2c24e11397bb7bb | 480 | 36402 | telemetry i1668 encounter 1 --player Argylltq --top 40, full output |
