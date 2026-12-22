"""throw_bears.py DB RUNS: every throw 1234734 that leaves a Feral at 62 percent health or less with another wave due (the first two waves of a volley): did Bear Form follow before the next wave (2.2 s), and did the next hit kill."""
import json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); n = bear = died = other = 0
for k, t, m, o, run in pulls:
    q = ",".join(map(str, m)); g = next(x for x, s in m.items() if s == "Feral"); V = []
    for x, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and payload like '%\"spell\":1234734,%' order by t", (run, o, o + t * 1000 + 500)):
        if not V or x - V[-1] > 10000: V.append(x)
    for v in V:
        for x, p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and type='taken' and payload like '%\"spell\":1234734,%'", (run, g, v - 100, v + 3300)):
            d = json.loads(p)
            if d["hp"] / d["max_hp"] > .62 or not d["hp"]: continue
            n += 1; form = [json.loads(z)["spell"] for z, in c.execute("select payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t", (run, g, x, x + 2200))]
            dead = c.execute("select 1 from event where run_id=? and guid=? and type='died' and t between ? and ?", (run, g, x, x + 2600)).fetchone()
            bear += 5487 in form; died += bool(dead); print(run, k, f"{(x - o) / 1e3:.0f} s left {100 * d['hp'] / d['max_hp']:.0f}% casts {form}{' DIED' if dead else ''}")
print(f"hits {n}, Bear Form before the next wave {bear}, killed by it {died}")
