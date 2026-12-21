# i1903ci raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903ci/bots-events-final.sqlite.zst` | f46f88d0c21c44b774258940d1ae65df | the slice telemetry database, final copy (after the stack stopped): run_id 4 = wave 1 (ua-ui, +2 uj), 5 = wave 2 (va-vi, vj), 6 = wave 3 (wa-wi, wk-wm, wj), 7 = wave 4 (xa-xi, xk-xm, xj; rebased onto i1903cg + i1903ch), 8 = wave 5 (ya-yf, ring retry check) |
| `$RUNTIME_ROOT/evidence/i1903ci/ours-w1.json` .. `ours-w5.json` | - | `ours_extract.py` output per wave (`survival.py` input) |
| `$RUNTIME_ROOT/evidence/i1903ci/bots-events-final-w6.sqlite.zst` | f16d4c5201afb98934fb8d2f09812626 | the slice telemetry database after wave 6 (the lane move; run_id 10 = za-zi +24, zj +2; runs 4-8 are waves 1-5); `ours-w6.json` is its `ours_extract.py` output |
