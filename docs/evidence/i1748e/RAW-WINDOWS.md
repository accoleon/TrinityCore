# i1748e raw windows

Archived under `stacks/evidence-archive-2026-12-11/docs/evidence/i1748e/` (not in the tree):

| file | what | md5 |
|---|---|---|
| bots-events.sqlite | the slice's event database, copied with the worldserver stopped; run_id 7 = calibration (rosters a, b; enc 99, 103), run_id 8 = after (0066d5d186, code 5dd305bdd1; enc 104-119), run_id 9 = before (ff65eb258189; enc 121-136) | 65288db85dadabafa6d74471a1210a0a |
| Server.log.calibration-run7.2026-12-12_02-48-39 | calibration boot, 18:21-18:48 PST | fe6bcc9b9d4234f1f2dc268b653a70c8 |
| Server.log.after-run8.2026-12-12_03-17-58 | after boot, 18:48-19:17 PST | 0a409a6513a25cf2642e9b3b349c9376 |
| Server.log.before-run9.2026-12-12_03-18 | before boot, 19:18-19:48 PST (copied while running, after the 16th kill) | 36ee61cc3c38dc7b3ecb848565112d35 |

Instance ids restart at every boot: read a side's Server.log only with its own run_id.
