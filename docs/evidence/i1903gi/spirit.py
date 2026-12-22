"""spirit.py: route pull 7 (the Spirit of Hunger, spawn 11000504) at the first gather: what the gather's decision took, where the tank's stand and each member are when the Spirit's fight begins, its distance to
its home, who struck it or was struck first and with what, and the puller's rows in the 12 s before."""
import json, math, sqlite3, state as S, load
c = sqlite3.connect(f"file:{load.DB}?mode=ro", uri=True); SP = 11000504; H = S.SP[SP][1:]
for n, q in S.parties().items():
    u, r = next((u, r) for u, r in q.cr.items() if r["spawn"] == SP); a = r["a"]; dec = [(t, d) for t, z, d in q.dec if t < a]
    took = ", ".join(f"{t:.0f} s {d['chosen']}/{d['ceiling']} {d['reason']}{' with 7' if any(x.split('.')[0] == '7' for x in d['route_pulls'].split(',')) else ' without 7'}" for t, d in dec[-2:])
    hit = [(s, "struck by " + q.p["members"][m][:4], x) for s, x, m in q.p["dmg"][u][5][:3]] + [(s, "strikes " + q.p["members"][g][:4], 0) for s, g, v, m, *_ in q.p["hits"] if v == u][:3]; hit.sort()
    yd = {name[:4]: (round(math.dist(q.where(g, a), H)), round(math.dist(q.where(g, a), q.where(q.p["tank"], a)))) for g, name in q.p["members"].items()}
    print(f"\n{n} +{q.p['level']}: decided {took}; in the fight at {a:.1f} s with {len(q.fighting(a)) - 1} others, dead {r['dead'] or 0:.0f} s; yd of each to its home / to the tank {yd}")
    print("   first hits:", "; ".join(f"{s:.1f} {w} {x / 1000:.0f}k" if isinstance(x, (int, float)) else f"{s:.1f} {w} {x}" for s, w, x in hit[:4]))
    for t, ty, f, g, p in c.execute("select t,type,feature,guid,payload from event where run_id=50 and guid in (%s) and t between ? and ? and (payload like '%%11000504%%' or payload like '%%245855%%' or type in ('leftover','add','joined','patrol','stand','chain','pulling','adds','aggro','stray')) and feature in ('pull','threat','controller','target','movement') order by t limit 9" % ",".join("?" * len(q.p["members"])), (*q.p["members"], q.p["t0"] + (a - 14) * 1000, q.p["t0"] + (a + 3) * 1000)):
        print(f"   {(t - q.p['t0']) / 1000:.1f} {f}.{ty} {p[:260]}")
