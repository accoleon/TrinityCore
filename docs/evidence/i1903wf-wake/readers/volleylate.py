"""volleylate.py ARCHIVE [PAUSES]: volleyplay.py's returns by spec, each with what the tank did: `tank moved` when the tank is over 5.5 yd from where it stood at the begin at 2 s after the landing (the melee go with it)."""
from common import *
from bisect import bisect
R = {}; near = {}
for k, v in KEYS.items():
    run, inst = v[1:3]; B = []
    for t, g, p in rows(k, "avoid", "hazard"):
        if p.get("spell_id") == 1247030 and p.get("cast_left_ms", 0) > 100 and p.get("what") == "ground":
            b = t + p["cast_left_ms"] - 3000
            if not any(abs(b - x) < 700 for x in B): B.append(b)
    pos = {g: c.execute("select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and hp>0 order by t", (run, g)).fetchall() for g in guids(k)}
    tank = guids(k, "tank")[0]
    def at(g, t):
        r = pos[g]; i = bisect(r, (t,))
        if not 0 < i < len(r): return None
        a, b = r[i - 1], r[i]; s = (t - a[0]) / max(b[0] - a[0], 1); return a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s
    for b in B:
        t0, t1 = at(tank, b), at(tank, b + 5000); moved = bool(t0 and t1 and math.dist(t0, t1) > 5.5)
        for g in pos:
            s, e = at(g, b), at(g, b + 3000)
            if not s or not e or math.dist(s, e) < 5.5: continue
            r = next((n / 10 for n in range(101) if (p := at(g, b + 3000 + n * 100)) and math.dist(p, s) < 5.5), None)
            R.setdefault((who(g), "tank moved" if moved else "tank stands"), []).append(r)
            h = c.execute("select min(t) from damage_done where run_id=? and guid=? and t>? and spell=0", (run, g, b + 3000)).fetchone()[0]
            if h: near.setdefault((who(g), "tank moved" if moved else "tank stands"), []).append((h - b - 3000) / 1000)
for key, x in sorted(R.items()):
    y = sorted(z for z in x if z is not None); h = sorted(near.get(key, [])); print(*key, "left", len(x), "back", len(y), "p25 median", (y[len(y) // 4], y[len(y) // 2]) if y else "-", "| first swing after the landing, median", round(h[len(h) // 2], 1) if h else "-")
