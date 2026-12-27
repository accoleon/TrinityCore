"""trips.py ARCHIVE...: every trip to a spawn that needs peace (use entries 245638, 245698): seconds ordered, begun and ended, yards, the walk's speed, the
rider's way rows on it, when the carried pack was opened, gathered and first engaged, the end's result; then the medians"""
import sys, subprocess, os
if len(sys.argv) > 2:
    for a in sys.argv[1:]: print("##", a, flush=True); subprocess.run([sys.executable, __file__, a])
    sys.exit()
from common import *
from statistics import median
walk = []
for k, (label, run, inst, start, end) in KEYS.items():
    boss = boss_at(k)
    carry = [(t, p) for t, _, p in rows(k, "pull", "carry")]
    opened = [t for t, p in carry if p.get("result") == "boss_opening"]
    gather = [t for t, p in carry if p.get("result") == "gather"]
    engaged = [t for t, _, p in rows(k, "pull", "engaged") if gather and t >= gather[0]]
    errands = [(t, g, p) for t, g, p in rows(k, "gate", "errand") if p.get("use_entry") in (245638, 245698)]
    for t, g, p in errands:
        uses = [u for u, ug, up in rows(k, "gate", "use", t, t + 90000, g) if up.get("spawn") == p["spawn"]]
        ends = [(u, up) for u, ug, up in rows(k, "gate", "use_end", t, t + 90000, g) if up.get("spawn") == p["spawn"]]
        ways = [f"{up.get('result')}@{(u - t) / 1000:.0f}" for u, ug, up in rows(k, "way", "round", t, uses[0] if uses else t + 40000, g)]
        begun = (uses[0] - t) / 1000 if uses else None
        if begun and p["yd"] > 30: walk.append(p["yd"] / begun)
        s = lambda x: f"{sec(k, x):.1f}" if x else "-"
        print(label, p["spawn"], MEMBERS[g][1][:6], f"ordered {s(t)} yd {p['yd']:.0f} begun {s(uses[0] if uses else None)} ({begun and round(begun, 1)} s, {begun and round(p['yd'] / begun, 1)} yd/s) ended {s(ends[0][0] if ends else None)} {ends[0][1]['result'] if ends else 'none'}"
              f" | opened {s(opened[0] if opened else None)} gather {s(gather[0] if gather else None)} engaged {s(engaged[0] if engaged else None)} boss {s(boss)} | way {ways}")
    holds = [f"{p['result']} {sec(k, t):.1f} left {p.get('left_ms')} draw {p.get('draw_ms')}" for t, p in carry if "peace" in p.get("result", "")]
    if holds: print("   ", holds)
print("yd/s over trips", len(walk), sorted(round(x, 1) for x in walk), "median", round(median(walk), 1) if walk else None)
