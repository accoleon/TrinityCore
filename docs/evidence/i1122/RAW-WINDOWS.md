# i1122 raw windows

| name | archived path | md5 | size |
|---|---|---|---|
| bots-events-i1122-run.sqlite (slice-i1122 event store, run_id 3 from t = 1795450127654 ms; earlier rows are the first boot without Bot.Debug.CombatMetrics) | stacks/evidence-archive-2026-11-23/docs/evidence/i1122/bots-events-i1122-run.sqlite | 913c3d01ffc38dcb1d03a82460ca287b | 62615552 |

`old-superseded.sqlite` in the same archive directory is an earlier backup of the same store, taken before the last three party-5 bots were logged out; ignore it.

Reproduce: `python3 -I analyze.py <sqlite> 1795450127654` (writes analysis.md text to stdout and per-bot-per-pull.csv).
