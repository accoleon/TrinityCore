# i1128 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1128/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | aa934eaf9cd4e08ff6b6d3cf66e680a1 | slice-i1128 event store (`sqlite3 .backup`); the six Stockade parties are `run_id = 2`, bot guids >= 74 (the first staged 10-bot set, guids 64-73, was deleted before this run and is excluded by guid) |
| Bots.log | 8eabf89ba1ba556b5525c094d5762a96 | the slice's current Bots.log |
| Server.log | 729e9f816f7ab016e3ad54ac76196298 | the slice's Server.log |

`python3 -I analyze.py <sqlite> 2 74` produces `analysis.txt`.

## Re-run (low-mana tier migration, priests restored to full mana before the queue opened)

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1128-rerun/`; the parties are `run_id = 4`, guids >= 74, from t >= 1795127351000 (the parties' entry; rows before it are the previous run's instances the bots logged back into and left). `python3 -I analyze.py <sqlite> 4 74 1795127351000` produces `analysis-rerun.txt`.

| file | md5 |
|---|---|
| bots-events.sqlite | 18824d3f54bcce0ba37a0a97c6199330 |
| Bots.log | 6055ad44b9c48adf7254d73f805d7c6e |
| Server.log | 4aa602f4e78ac97500caaa23618bf68f |
