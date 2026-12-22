# Raw windows

| file | md5 | holds |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903hf/wave.sqlite.zst` | 21e6e8a964ae39e776a724dbb00d2723 | telemetry of the slice, run_id 3, build 1c328363832: gather parties ga-gd, Sentinel parties sa-si |

Read only: `i1903hb/check.sqlite.zst` run 5 (h5) and `i1903gy/check.sqlite.zst` run 4 (n1).
Readers: `../i1903gy/ex.py DB 3 OUT.pkl g|s`, then `gathers.py` / `sentinel.py` on the pickle.
