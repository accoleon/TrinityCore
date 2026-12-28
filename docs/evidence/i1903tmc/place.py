"""place.py DB...: where the members stood as a Glacial Tomb landed, by role: yards to the tank and to the nearest Avatar, the share whose tomb stood beyond the tank's
8 yd (the area damage does not count there) and beyond Pulverize; waves with and without a strike after them."""
import sys, collections, math, json, statistics as st
from rates import load, TOMB
for db in sys.argv[1:]:
    D = collections.defaultdict(list); worst = collections.Counter()
    for c, inst, key, m, mem, unit, waves, fit in load(db):
        land = [t for t, q in c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%'") if json.loads(q)["instance_id"] == inst]
        for w, tombs in waves:
            strike = any(w + 1000 < t < w + 10500 for t in land)
            pos = {}
            for t, g, x, y in c.execute("select t,guid,x,y from member_sample where instance_id=? and t between ? and ? order by abs(t-?) desc", (inst, w - 600, w + 600, w)): pos[g] = (x / 100, y / 100)
            av = {}
            for t, u, x, y in c.execute("select t,unit,x,y from creature_sample where instance_id=? and t between ? and ?", (inst, w - 900, w + 900)):
                if unit[u][0] == 241869: av[u] = (x / 100, y / 100)
            tank = next((pos[g] for g in mem if mem[g][1] == "tank" and g in pos), None)
            if not tank or not av: continue
            for g in mem:
                if g not in pos or mem[g][1] == "tank": continue
                role = "healer" if mem[g][1] == "healer" else "ranged" if mem[g][2] in (258, 262) else "melee"
                for k in (role, role + (" strike" if strike else " none")): D[k].append((math.dist(pos[g], tank), min(math.dist(pos[g], a) for a in av.values())))
                if math.dist(pos[g], tank) > 9.5: worst[mem[g][2], "strike" if strike else "none"] += 1
    print("==", db.split("/")[-1])
    for k, v in sorted(D.items()):
        T, A = sorted(q[0] for q in v), sorted(q[1] for q in v); p = lambda z, f: z[int(f * (len(z) - 1))]
        print(f"  {k}: n {len(v)} | to the tank median {p(T,.5):.1f} p75 {p(T,.75):.1f} p90 {p(T,.9):.1f}, beyond 9.5 yd {100*sum(t>9.5 for t in T)/len(T):.0f} % | to the Avatar median {p(A,.5):.1f} p75 {p(A,.75):.1f} p90 {p(A,.9):.1f}, beyond 13.5 {100*sum(a>13.5 for a in A)/len(A):.0f} %")
    print("  beyond 9.5 yd of the tank by spec:", dict(worst))
