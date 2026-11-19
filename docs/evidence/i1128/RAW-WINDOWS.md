# i1128 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1128/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | aa934eaf9cd4e08ff6b6d3cf66e680a1 | slice-i1128 event store (`sqlite3 .backup`); the six Stockade parties are `run_id = 2`, bot guids >= 74 (the first staged 10-bot set, guids 64-73, was deleted before this run and is excluded by guid) |
| Bots.log | 8eabf89ba1ba556b5525c094d5762a96 | the slice's current Bots.log |
| Server.log | 729e9f816f7ab016e3ad54ac76196298 | the slice's Server.log |

`python3 -I analyze.py <sqlite> 2 74` produces `analysis.txt`.
