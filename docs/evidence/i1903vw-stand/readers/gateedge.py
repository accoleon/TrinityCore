"""gateedge.py ARCHIVE...: every `melee_gate` stand of cause `walk_path` at a sleeping boss, grouped by where its walk begins: yards outside the boss's notice (negative: inside), the seconds of
the spans, and what `BotWayRules::EntersNotice` answers for the refused point as it is and with a begin less than EDGE yards outside read as one inside."""
import sys, math
EDGE, SPARE = 1.0, 5.0
def enters(a, m, edge): return m < (min(a - 0.1, 1.0 - SPARE) if a < edge else 0.0)
for f in sys.argv[1:]:
    sys.argv = ['x', f]; sys.modules.pop('common', None)
    from common import *
    import bisect as B
    out = []
    for k, v in KEYS.items():
        for g in guids(k):
            cur = None
            for t, _, p in rows(k, "pull", "melee_gate", guid=g):
                if p.get("result") != "stand" or p.get("why") != "walk_path": continue
                u = c.execute("select s.x/100.0,s.y/100.0 from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=? and s.t<=? order by s.t desc limit 1", (v[1], v[2], p["nearest_entry"], t)).fetchone()
                w = c.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1", (v[1], g, t)).fetchone()
                if p["nearest_entry"] == 244100: u = (4587.1, -5213.5)
                if not u or not w: continue
                begin = p["margin_yd"] + math.dist(w, u) - math.dist((p["x"], p["y"]), u)
                if cur and t - cur[1] < 1500: cur[1] = t; cur[2].append((begin, p["margin_yd"]))
                else: cur = [t, t, [(begin, p["margin_yd"])], k, g, p["nearest_name"]]; out.append(cur)
    out = [o for o in out if o[1] - o[0] > 5000]
    print(f.split('/')[-1], 'stands over 5 s:', len(out))
    for t, e, r, k, g, n in out:
        print(f"  {KEYS[k][0]} {sec(k, t):.0f} s {who(g)} {(e - t) / 1000:.1f} s at {n}: begins {min(a for a, _ in r):.2f} to {max(a for a, _ in r):.2f} yd outside, points {len(r)}, refused as it is {sum(enters(a, m, 0.0) for a, m in r)}, with the edge {sum(enters(a, m, EDGE) for a, m in r)}")
