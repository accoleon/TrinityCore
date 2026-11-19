# i1082-run2 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1082-run2/`:

| file | md5 | content |
|---|---|---|
| bots-events.sqlite | ede7939d0fe784f55509c9c9b99bd996 | slice-i1082 event store; this run is `run_id = 4` (build fe7dc0303db2); window 20 min from t=1795115124505 (first party entering) to t=1795116324505 |
| Bots.log | 763f5af3615dd2abab343c6e38c3fafe | the slice's current Bots.log at stack down |

`analyze.py <sqlite> [end_t]` produces `analysis-window20min.txt` (cut at the 20 min end) and `analysis-full.txt` (to stack stop).
