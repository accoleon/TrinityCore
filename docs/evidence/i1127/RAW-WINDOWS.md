# i1127 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1127/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | 9050fb2fd1d6ea35b05fdc11a97d965f | slice-i1127 event store (`sqlite3 .backup`); the six parties are `run_id = 3`, groups Party-0-...08 to ...0D (earlier groups 02-07 are a discarded first staging whose bots were deleted) |
| Bots.log | 96774553d87ee0304cc9c27c66a44390 | the slice's Bots.log (current file) |
| Server.log | ede9295c015fda47f143e75566c194f3 | the slice's Server.log |

`python3 -I analyze.py <sqlite> 3 0` produces `analysis.txt`; `acceptance.check` is run with `observe slice-i1127 check`.
