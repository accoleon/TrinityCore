# Item 1235: raw windows

Archived under `stacks/evidence-archive-2026-11-26/docs/evidence/i1235-sentinel/` (not in the tree):

| file | md5 | what |
|---|---|---|
| trace-e9876f280b-Server.log | 86cdee66a0da43fb7f24b7594f6d3735 | Server.log of the trace boot (build e9876f280b+root logger INFO): one organic Sentinel fight (Cotanka) and two staged ones (Cotankb, Cotankc parties teleported into the room) |
| trace-e9876f280b-sentinel-lines.log | aff98327da9b42d3cd280dc3b265ed0d | the `Sentinel of Winter` INFO lines of that log (the `result 172` / `stunned 1` refusals) |
| soak9-491cd93f68-Server.log | f5bbcfc02d4f97548f4dd12aeb709769 | Server.log of the acceptance round, 9 finder parties at once, build 491cd93f68 (rotated file Server.log.2026-11-27_04-25-38) |
| soak9-491cd93f68-Bots.log | 7b8393227f19e2bebc04620953e4b70c | Bots.log from that boot, the rotated files in order |
| bots-events.i1235-soak9-491cd93f68.sqlite | 130838090d803a3495f29692cbb6ed77 | the slice's bot event log (`.backup`), covering the trace, the 3x3 round 1 and the acceptance round (1795751878258-1795753538893 ms) |

Tallies: `python3 -I sentinel-tally.py soak9-491cd93f68-Server.log bots-events.i1235-soak9-491cd93f68.sqlite --since-ms 1795751878258 --others`
-> `soak9-tally.txt`; `python3 -I b-summary.py bots-events.i1235-soak9-491cd93f68.sqlite --since-ms 1795751878258 --until-ms 1795753538893`
-> `soak9-runs.txt` (instances 10-16 are finder groups the requeue formed after the round, not runs).
