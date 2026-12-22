"""opener.py: the first gather of the +24 parties (and the +20 ones of 9 and more) from the tank's stand: seconds until 60/70/90 % of the fighting creatures are within 8 yd of the tank, each dealer's distance to the
tank at 0, 5 and 10 s, its first damage on three creatures within a second, its damage at 0-5, 5-10, 10-20 s (M), and its seconds under a threat hold."""
import collections, json, math, sqlite3, state as S, load
P = S.parties(); c = sqlite3.connect(f"file:{load.DB}?mode=ro", uri=True)
for n, q in P.items():
    sp = [(s, d) for s, d in q.p["stand_pack"] if d["stand"]]
    if not sp or sp[0][0] > 60 or n in ("tc", "td", "te"): continue
    z = sp[0][0] - sp[0][1]["s"]; w = [(s - z, d) for s, d in sp if s < z + 40]
    f = lambda k: next((f"{t:.0f}" for t, d in w if d["fighting"] and d["near"] >= k * d["fighting"]), "-")
    print(f"\n{n} +{q.p['level']} stand at {z:.0f} s, {w[0][1]['fighting']} creatures; 60/70/90 % near after {f(.6)}/{f(.7)}/{f(.9)} s; near at 0,3,6,9,12 s:", *[min(w, key=lambda x: abs(x[0] - a))[1]["near"] for a in (0, 3, 6, 9, 12)])
    for g, name in q.p["members"].items():
        if g == q.p["healer"]: continue
        dm = [(s - z, a, u) for u, r in q.p["dmg"].items() for s, a, m in r[5] if m == g and z - 25 < s < z + 40]; dm.sort()
        multi = next((t for t, a, u in dm if t > -15 and len({y for x, _, y in dm if t <= x < t + 1}) >= 3), None)
        b = lambda x, y: sum(a for t, a, u in dm if x <= t < y) / 1e6
        yd = [math.dist(q.where(g, z + a), q.where(q.p["tank"], z + a)) for a in (0, 5, 10)]
        h = [json.loads(p) for p, in c.execute("select payload from event where guid=? and run_id=50 and feature='target' and type='threat_hold' and t between ? and ?", (g, q.p["t0"] + z * 1000, q.p["t0"] + (z + 10) * 1000))]
        casts = [((t - q.p["t0"]) / 1000 - z, json.loads(p)) for t, p in c.execute("select t,payload from event where guid=? and run_id=50 and feature='rotation' and type in ('cast_verified','cast') and t between ? and ? order by t", (g, q.p["t0"] + (z - 3) * 1000, q.p["t0"] + (z + 12) * 1000))]
        print(f"  {name[:4]} yd {yd[0]:.0f}/{yd[1]:.0f}/{yd[2]:.0f} three struck at {multi if multi is None else round(multi, 1)} damage {b(-20,0):.1f} | {b(0,5):.1f} {b(5,10):.1f} {b(10,20):.1f}  holds", dict(collections.Counter(x.get("what") for x in h)), " ".join(f"{t:.0f}:{d['spell']}" for t, d in casts if 'spell' in d)[:210])
