# Raw windows

| file | md5 | holds |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903hn/waves.sqlite.zst` | c6cd45ae4ed01efcbb23e85119c2adb8 | telemetry of the slice: run_id 3 = na-nf (build b07ffa28741), run_id 5 = oa-of (build 152880063de) |

Read only: `$RUNTIME_ROOT/evidence/i1903hf/wave.sqlite.zst` run 3 (ga-gd), `$RUNTIME_ROOT/evidence/i1903gz/bots-events-i1903gz.sqlite.zst` runs 6 and 7 (pe, pf).
Readers: `../i1903gy/ex.py DB RUN OUT.pkl PREFIX`, then `legs.py`, `together.py`, `joined.py`, `pack.py` and `../i1903hf/gathers.py` on the pickle; `ref.py` writes the reference's events, `reft.py` and `refc.py` read them (paths under /tmp/hn).
