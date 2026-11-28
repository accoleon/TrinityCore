# Item 1266: raw windows

Archived under `stacks/evidence-archive-2026-11-28/docs/evidence/i1266-echoing-maul/` (not in the tree):

| file | md5 | what |
|---|---|---|
| round-Server.log | 34a722d47ae29be573a37f3c22aa48db | Server.log of the round (slice log `Server.log.2026-11-28_10-21-08`: the 9 Den of Nalorakk Normal finder parties, instances 10-18, binary of slice/slice-i1266 d0590b8da9) |
| round-Bots.log | d266a38aa2316bb1b0b8a86f150d0f89 | Bots.log of the same window |
| bots-events.i1266-round.sqlite | 1562677617611a4dbce73f23962a805a | the slice's bot event log (`.backup`); round window 1795859095155 ms (queue re-enabled) to 1795860757112 ms (the finder's second round, instances 19+, starts) |

Tallies (this directory): `maul-tally.py round-Server.log` -> `maul-tally.txt`; `avoid-tally.py <sqlite> --since-ms 1795859095155`
-> `avoid-tally.txt`; `b-summary.py <sqlite> --since-ms 1795859095155 --until-ms 1795860757112` -> `run-summary.txt`;
`slash-origin.py round-Server.log` -> `slash-origin.txt`; killing blows by spell in the window -> `killing-blows.txt`;
`grep -cE` of the script's lines -> `round-line-counts.txt`.
