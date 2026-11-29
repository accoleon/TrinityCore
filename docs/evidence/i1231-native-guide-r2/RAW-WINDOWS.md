# Item 1231 run 2: raw windows

Archived under `stacks/evidence-archive-2026-11-28/docs/evidence/i1231-native-guide-r2/` (not in the tree).
Round window (bot event log `t`, wall ms): 1795921567656 (queue on, `reload config`) - 1795923462926 (queue off, `reload config`).

| file | md5 | what |
|---|---|---|
| round-Server.log | 9cca9a14d4021ffcf72a9079bfbae11c | the slice's Server.log of the round (rotated by the closing `reload config`, binary c9d0448e12), instances 10-18 are the round, 19+ the finder's next round |
| round-Bots.log | 636bb66f9f8bc208ad48c3128ef84a50 | Bots.log of the same window |
| bots-events.round.sqlite | 45583073d200606efae149dea84b413f | the bot event log after the round (`VACUUM INTO`) |

Tallies (this directory): `run3-tally.py round-Server.log --max-instance 18` -> `round-tally.txt`;
`party-report.py <sqlite> --since-ms 1795921567656 --max-instance 18` -> `party-report.txt`;
`pyre-uses.py` (same arguments) -> `pyre-uses.txt`; `b-summary.py` / `tally.py` (item 1219's) -> `b-summary.txt`.
