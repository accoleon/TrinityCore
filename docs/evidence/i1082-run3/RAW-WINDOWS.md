# i1082-run3 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1082-run3/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | a23f2af37e4ceab3cd8c0dc565ba3f2d | slice event store / Bots.log at stack down |
| Bots.log | e512461908f4c69eca020519c06fa740 | slice event store / Bots.log at stack down |

Window 1: `run_id = 5` (build 2a945e16a0 source), 20 min from t=1795116912328; analysis-window20min.txt. Window 2: `run_id = 6` (same build, test fixture creature row 99401201 in the slice world DB, deleted after), 10 min from t=1795118192000; analysis-window2-10min.txt. `analyze.py` / `analyze-w2.py` take <sqlite> [end_t].
