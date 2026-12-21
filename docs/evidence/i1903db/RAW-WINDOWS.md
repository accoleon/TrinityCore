# i1903db raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903db/bots-events-final.sqlite.zst` | f20032856cda0ceef87fd63a06c8771f | the slice telemetry database, final copy (`VACUUM INTO` after round 2): run_id 3 = the first round-1 boot cut by the forecast fix (ma-mj, na-nj), 4 = round 1 (pa-pj, qa-qj), 5 = round 2 (ra-rj, sa-sj) |

The cz run 7 tables (`cz-run7-*`) read `$RUNTIME_ROOT/evidence/i1903cz/bots-events-final.sqlite.zst` (bcc8807795af7e83080b7cfb4e360ee4), run_id 7.
