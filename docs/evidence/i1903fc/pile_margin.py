#!/usr/bin/env python3
"""Which pile the boss would take at each second of our recorded pulls, from where the Brewmaster stands (the boss follows it to melee reach):
before the first pile (90%, the first 40 s) all three, after it (70%, 40-100 s) with the Bone Pile used.  usage: pile_margin.py DB:RUNS"""
import collections, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
import hoardlib as h
PILE = {"bone": (4266.4, -5266.6), "meat": (4267.3, -5214.1), "mushroom": (4212.3, -5235.7)}; SLAM = (4246.5, -5240.9)
con, runs = h.connect(sys.argv[1])
def pick(x, y, used):
    d = sorted((math.hypot(x - q[0], y - q[1]), p) for p, q in PILE.items() if p not in used)
    return d[0][1], d[1][0] - d[0][0]
print("from the slam spot: first %s by %.1f yd, second %s by %.1f yd" % (*pick(*SLAM, ()), *pick(*SLAM, ("bone",))))
for what, lo, hi, used in (("first pile, 10-40 s", 10, 40, ()), ("second pile, 40-100 s", 40, 100, ("bone",))):
    n = collections.Counter(); near = 0
    for p in h.pulls(con, runs):
        brew = next(g for g, s in p["members"].items() if s == "Brew"); dead = min([a for a, g, _ in p["deaths"] if g == brew] or [1e9])
        for t in range(lo, hi):
            if t >= dead or p["start"] + t * 1000 > p["end"]: break
            r = con.execute("select x, y from event where guid=? and t<=? and t>=? and x is not null order by t desc limit 1", (brew, p["start"] + t * 1000, p["start"] + t * 1000 - 5000)).fetchone()
            if not r: continue
            d = math.dist(r, SLAM); k = min(4.0, d) / d if d else 0     # the boss stands up to 4 yd short of the tank, on the slam spot's side
            x, y = r[0] - (r[0] - SLAM[0]) * k, r[1] - (r[1] - SLAM[1]) * k
            q, m = pick(x, y, used); n[q] += 1; near += m < 3
    s = sum(n.values()); print(f"{what}: {s} seconds of living tanks;", ", ".join(f"{q} {v / s:.0%}" for q, v in n.most_common()), f"; margin under 3 yd {near / s:.0%}")
