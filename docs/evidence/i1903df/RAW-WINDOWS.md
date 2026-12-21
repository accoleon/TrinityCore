# i1903df raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903df/bots-events-final.sqlite.zst` | 65f3236b434b040ed7662206484366c1 | the slice telemetry database, final copy (`VACUUM INTO` 25 min into wave 2): run_id 2 = wave 1 (wa-wi +24, build 82392636316), run_id 3 = wave 2 (xa-xi +24, rotation 66b93e31fac on the same binary; wave 1's bots also logged back in under run 3, so read it with `--party xa,...,xi`) |

Baseline: `$RUNTIME_ROOT/evidence/i1903dc/bots-events-final.sqlite.zst` run_id 5 (wave 3, va-vi).
