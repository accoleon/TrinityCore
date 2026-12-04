# Raw windows for the i1431 evidence set

- `stacks/evidence-archive-2026-12-04/docs/evidence/i1431/bots-events.sqlite` (md5 76afd770c654e79acc75464ef58e1507): the slice-i1431 bot events
  database after the fix run (binary 121d2fe867f5). Bot Hornfresh (guid 92) staged at step_order 269 at 12:50:50 PST;
  Hornpal (guid 91) is the run on 4347ce3fac, before the objective_remaining fix, that held at step 445 (wait_respawn).
- Baseline: `stacks/evidence-archive-2026-12-04/docs/evidence/i1429/bots-events.sqlite`, Glidesix, the talk loop at step 445
  from 12:34:34 PST.

`hornfresh-68797-68798-events.tsv` is the curated excerpt; `acceptance.check` is the check
(`tools/observe/observe slice-i1431 check docs/evidence/i1431/acceptance.check`, 5/5 PASS).
