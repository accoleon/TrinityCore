# Raw windows

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-11/docs/evidence/i1748c/bots-events.sqlite | 997961b38003e4a652fae5b6a8b80446 | the slice's bot event log (SQLite backup taken at 16:10 PST as the slice stopped): run_id 2 = before (bots e538bd13da), run_id 3 = after 1a34374e93 (superseded), run_id 4 = after bc3e38de74 (superseded), run_id 5 = after 8e33f0cc19; every table in this set is made from it with owners.py, the i1748b evcount.py and sidebyside.py, and `telemetry encounter --ref --json` |
