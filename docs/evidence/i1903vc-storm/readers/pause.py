"""pause.py ARCHIVE [PREFIX]: per key the storm's pause in the ridge's draw (seconds after the Frigid Maulers' first blow, begin and end) and what stopped the snow field's draw, beside the ridge's seconds."""
from common import *
import statistics as S
pre = sys.argv[2] if len(sys.argv) > 2 else ""; acc = {}
for k, (label, run, inst, start, end) in KEYS.items():
    if pre and not MEMBERS[guids(k)[0]][1][-3:].startswith(pre): continue
    e = {}
    for t, g, p in rows(k, "pull", "engaged"):
        if p.get("spawn_id"): e.setdefault(p["spawn_id"], sec(k, t))
    a = e.get(12195031); m = min((e[s] for s in (12195071, 12195072) if s in e), default=None)
    if a is None or m is None: continue
    z = next((sec(k, t) for t, in c.execute("select opened_ms from encounter where run_id=? and instance_id=? and encounter_id=3208 order by 1", (run, inst)) if sec(k, t) > m), None)
    ch = [(sec(k, t), p.get("result"), p.get("why")) for t, g, p in rows(k, "pull", "chain") if p.get("result") in ("pause", "pause_end", "stop")]
    ridge = [f"{r} {w or ''} {t - m:+.0f}" for t, r, w in ch if m - 5 < t < m + 60]
    field = [f"{w} +{t - a:.0f}" for t, r, w in ch if r == "stop" and a <= t < m - 5]
    paused = any(x.startswith("pause ") for x in ridge)
    print(f"{label} {ROUTE[k][:5]} ridge {'-' if z is None else round(z - m)} | {ridge} | snow field stopped {field}")
    if z: acc.setdefault((ROUTE[k], paused), []).append(z - m)
for (r, p), v in sorted(acc.items()): print(f"{r} {'with' if p else 'without'} the pause: {len(v)} keys, median ridge {S.median(v):.0f} s")
