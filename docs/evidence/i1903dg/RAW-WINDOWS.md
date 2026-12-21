# i1903dg raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903dg/bots-events-final.sqlite.zst` | bd2efeee6ed3c62da0942129ae4f6cfd | the slice telemetry database, final copy (`VACUUM INTO` after the final waves were stopped): run_id 2 = first wave on 65051267945 (wa-wi, stopped at ~13 min by the rotation fix), 3 = xa-xi on 56d5cef59e1 (cut at ~8 min when the stack was stopped), 5 = ka-ki 30 min + ma-mi ~6 min on 56d5cef59e1 (the intermediate build), 6 = na-ni + pa-pi concurrently on 45efbe59536 (Keg Smash yields to Celestial Infusion), stopped at 6.5 min |

Baseline: `$RUNTIME_ROOT/evidence/i1903dc/bots-events-final.sqlite.zst` run_id 5 (va-vi).
