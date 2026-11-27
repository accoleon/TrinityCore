# Item 1237: raw windows

Archived under `stacks/evidence-archive-2026-11-26/docs/evidence/i1237-gate/` (not in the tree):

| file | md5 | what |
|---|---|---|
| soak9-e3dbb2d80d-Server.log | d66c2fac05f2fa855fc5923aed3416b2 | Server.log of the round's boot (build e3dbb2d80d), 9 finder parties at once |
| soak9-e3dbb2d80d-Bots.log | d79c364dd24fc55616123a252e345460 | Bots.log of that boot (current file; the rotated ones predate the round) |
| bots-events.i1237-soak9-e3dbb2d80d.sqlite | 339fd33b293a8968a83f5c3a7237d23a | the slice's bot event log (`.backup`), round window 1795756359304-1795757289629 ms |

Tallies: `python3 -I gate-tally.py bots-events.i1237-soak9-e3dbb2d80d.sqlite --since-ms 1795756359304 --until-ms 1795757289629`
-> `soak9-gate-tally.txt`; the same script on item 1235's archived DB (`--since-ms 1795751878258 --until-ms 1795753538893`,
first rows) -> `old-soak9-gate-tally.txt`.
