# Item 1244: raw windows

Archived under `stacks/evidence-archive-2026-11-27/docs/evidence/i1244-walk-sight/` (not in the tree):

| file | md5 | what |
|---|---|---|
| soak9-Server.log | 0a74dd7dd5b36d0e8ad5f01e0580e0a1 | Server.log of the round's boot, 9 finder parties at once (dungeon 3051) |
| soak9-Bots.log | 48fe5ab831db0846ce728cff2b581e68 | Bots.log of that boot (current file) |
| bots-events.i1244-soak9.sqlite | b127df79cd58028ec360faed7d44829d | the slice's bot event log (`.backup`), round window 1795829400000-1795831409784 ms |

Tallies: `python3 -I walk-sight-tally.py <db> --since-ms 1795829400000 --until-ms 1795831409784 --max-instance 9` ->
`walk-sight-tally.txt`; `gate-tally.py` (same window, all instances) -> `soak9-gate-tally.txt`; `b-summary.py` run table in
`run-summary.txt`. Instances 10-16 are the finder's second round started after the first parties finished; they are not
part of the measurement.
