"""gate.py DB: spans of a melee member that stands out under `melee_gate` (its rows at most 1.5 s apart, or from a `stand` row to its next blow), by cause; `begins inside`: the refused point is where it stands."""
from common import *
S = []
for k, v in KEYS.items():
    run, inst, st = v[1:4]
    for g in guids(k):
        cur = None
        for t, _, p in rows(k, "pull", "melee_gate", guid=g):
            stand = p.get("result") == "stand" or p.get("what") == "stand"
            if not stand: continue
            why = p["why"]
            if cur and t - cur[1] < 1500: cur[1] = t; continue
            if cur: S.append(cur)
            w = c.execute("select x,y from event_row where run_id=? and guid=? and t=? and feature='pull' and type='melee_gate' limit 1", (run, g, t)).fetchone()
            x, y = p.get("x", p.get("test_x")), p.get("y", p.get("test_y"))
            cur = [t, t, k, g, why, p.get("nearest_name", "-"), math.hypot(x - w[0], y - w[1]) < 1, p.get("target")]
        if cur: S.append(cur)
out = []
for t, e, k, g, why, near, own, target in S:
    run, st = KEYS[k][1], KEYS[k][3]
    if e - t < 1500:
        n = c.execute("select min(t) from damage_done where run_id=? and guid=? and t>?", (run, g, t)).fetchone()[0]; e = min(n or t, t + 120000)
    dead = c.execute(f"select count(*) from event_row where run_id={run} and feature='death' and type='died' and guid in ({','.join(map(str, guids(k)))}) and t between {t} and {e + 5000}").fetchone()[0]
    if e - t > 5000: out.append(((e - t) / 1000, KEYS[k][0], sec(k, t), who(g), why, near, "begins inside" if own and why == "walk_path" else "", target, dead))
out.sort(reverse=True)
print(f"spans {len(S)}, over 5 s: {len(out)}, {sum(o[0] for o in out):.0f} s, deaths {sum(o[-1] for o in out)}")
by = {}
for o in out: a = by.setdefault((o[4], o[5], o[6]), [0, 0, 0]); a[0] += 1; a[1] += o[0]; a[2] += o[-1]
for x, a in sorted(by.items(), key=lambda z: -z[1][1]): print(f"  {' '.join(filter(None, x))}: {a[0]} spans, {a[1]:.0f} s, deaths {a[2]}")
for o in out[:6]: print("   ", f"{o[0]:.1f} s", *o[1:2], f"at {o[2]:.0f}", *o[3:])
