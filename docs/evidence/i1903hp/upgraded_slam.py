"""upgraded_slam.py DB RUNS: in the execute phase (boss below 35 percent): seconds Master of Warfare 1269391 stands a pull and Heroic Strikes 1269383 cast with it; the reference's strikes by the
casts that came between the buff and its strike."""
import collections, json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); sp = mpc.Spells()
gain = use = lost = 0; between = collections.Counter(); wait = []
for k, t, m, o, run in pulls:
    for g, s in m.items():
        if s != "Arms": continue
        on = None; q = []
        for x, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('aura','cast_verified') order by t", (run, g, o + 120000, o + t * 1000)):
            d = json.loads(p); i = d["spell"]
            if ty == "aura" and i == 1269391:
                if d["what"] == "apply": on = x; q = []; gain += 1
                elif d["what"] == "remove" and on:
                    if d["remaining_ms"] < 300: lost += 1
                    else: use += 1; wait.append((x - on) / 1e3); between.update(q)
                    on = None
            elif ty == "cast_verified" and on: q.append(sp.name(i))
print("gained", gain, "used", use, "ran out", lost, "median wait", sorted(wait)[len(wait) // 2] if wait else None, between.most_common(8))
