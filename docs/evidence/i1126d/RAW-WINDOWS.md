# i1126d raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1126d/`:

| file | md5 |
|---|---|
| bots-events.sqlite (`sqlite3 .backup`) | 45d6ea9d8a89d3d1aa71d021f02b58b8 |
| Bots.log | 9c6dcdc112561683b054bba1811d5cfe |
| Server.log | b5f042d5ae1ec5d75648dfd49c0da4e4 |

`run_id = 2` (the boot that loaded Bot.Debug.CombatMetrics = 1), slice-i1126c, binary f32214ee5a00. QueueWithoutPlayer = 1 + `reload config` at 21:24:58 UTC.
`python3 -I analyze.py <sqlite> 2 > analysis.txt`. The store holds later re-queued runs of the same parties; analysis.txt reads each party's first run only.
