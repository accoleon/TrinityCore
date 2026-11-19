# i1125 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1125/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | 3a33b2677139123e4223dc6fc22451df | slice-i1125 event store (`sqlite3 .backup` at 13:04 PST); this run is `run_id = 4` (build 636a9ed60494+, the fixed build); the five parties enter map 34 at t=1795121538986 |
| Bots.log | 6fb520d4c3cf4a4a4500697f128ba554 | the slice's Bots.log from the five-party queue (rotated 20-55-49 part + current) |
| Server.log | ede94fa76124870201647b1be837a388 | the slice's Server.log over the same window: `spells.monk` lines (Purifying Brew at debug; Shuffle, Stagger absorb and Brews at trace after the appender reload at 12:56 PST) |

`analyze.py <sqlite> 4` produces `analysis.txt`; `acceptance.check` is run with `tools/observe/observe slice-i1125 check acceptance.check`.
