"""smoke.py DB: the gather_max decision rows, the priority_enemy rows, and each Rotten Supplies hit beside the first
hazard row of a standing Rotten Ground (point false) at the spot the member was hit."""
import json, sqlite3, sys, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
rows = [(t, f, ty, g, x, y, json.loads(p)) for t, f, ty, g, x, y, p in c.execute("select t,feature,type,guid,x,y,payload from event order by t,id")]
for t, f, ty, g, x, y, p in rows:
    if f == "pull" and ty == "capacity" and p.get("result") == "decide":
        print("decide", t, {k: p.get(k) for k in ("seq", "chosen", "beside", "ceiling", "gather_max", "candidates", "reason", "route_pulls")})
pr = [(t, p["entry"], p["guid"]) for t, f, ty, g, x, y, p in rows if ty == "priority_enemy"]
print("priority_enemy rows", len(pr), pr[:6])
hits = [(t, g, x, y) for t, f, ty, g, x, y, p in rows if f == "damage" and ty == "taken" and p.get("spell") == 1297699]
pools = [(t, p["hazard_x"], p["hazard_y"], p["point"]) for t, f, ty, g, x, y, p in rows if ty == "hazard" and p.get("spell_id") == 1297701 and "hazard_x" in p]
ann, seen = [], []
for t, g, x, y in hits:
    at = lambda u, a, b: t <= u <= t + 4000 and abs(a - x) < 0.2 and abs(b - y) < 0.2
    a = [u - t for u, hx, hy, pt in pools if pt and at(u, hx, hy)]
    s = [u - t for u, hx, hy, pt in pools if not pt and at(u, hx, hy)]
    ann += a[:1]
    seen += s[:1]
    print("hit", t, "guid", g, round(x, 1), round(y, 1), "announced +ms", a[:1], "standing pool first seen +ms", s[:1])
q = lambda v: (len(v), min(v), sorted(v)[len(v) // 2], max(v)) if v else (0,)
print("hits", len(hits), "announced (n,min,median,max ms)", q(ann), "standing", q(seen))
ticks = collections.Counter((g, t // 500) for t, f, ty, g, x, y, p in rows if f == "damage" and ty == "taken" and p.get("spell") == 1297701)
print("Rotten Ground ticks", sum(ticks.values()), "member half-seconds with two or more", sum(v > 1 for v in ticks.values()))
print("deaths", sum(1 for t, f, ty, g, x, y, p in rows if f == "damage" and ty == "taken" and p.get("killed")))
