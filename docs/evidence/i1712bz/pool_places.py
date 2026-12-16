#!/usr/bin/env python3
"""Congealed Gore pools of a slice run against the controller's drop_edge spread orders.
usage: pool_places.py <pool lines (observe logs --grep "pool at the ichor's bearer")> <orders (bar-separated: bot|state|x|y|travel|land_in_ms|t)>"""
import math, re, sys, collections
pools = []
for line in open(sys.argv[1]):
    m = re.search(r"t=([\d.]+)s (i\d+)\].* on (\S+) - pool at the ichor's bearer \(([-\d.]+), ([-\d.]+)\), ([\d.]+) yd", line)
    if m:
        pools.append(dict(t=float(m[1]), inst=m[2], bot=m[3], x=float(m[4]), y=float(m[5]), centre=float(m[6])))
spots = collections.defaultdict(list)
for line in open(sys.argv[2]):
    bot, state, x, y, travel, land, t = line.strip().split("|")
    if state in ("issued",):
        spots[bot].append((float(x), float(y), float(travel)))
print(f"{'pull':4} {'t_s':>6} {'bearer':14} {'x':>7} {'y':>7} {'centre_yd':>9} {'spot_yd':>7} {'walk_yd':>7} {'near_pool_yd':>12}")
by = collections.defaultdict(list)
for p in pools:
    cand = spots.get(p["bot"], [])
    best = min(cand, key=lambda s: math.hypot(s[0]-p["x"], s[1]-p["y"])) if cand else None
    sd = math.hypot(best[0]-p["x"], best[1]-p["y"]) if best else float("nan")
    others = [q for q in by[p["inst"]]]
    near = min((math.hypot(q["x"]-p["x"], q["y"]-p["y"]) for q in others), default=float("nan"))
    by[p["inst"]].append(p)
    p["spot"] = sd
    print(f"{p['inst']:4} {p['t']:6.1f} {p['bot']:14} {p['x']:7.1f} {p['y']:7.1f} {p['centre']:9.1f} {sd:7.1f} {best[2] if best else float('nan'):7.1f} {near:12.1f}")
c = sorted(p["centre"] for p in pools)
at = sum(1 for p in pools if p["spot"] <= 2.5)
print(f"pools {len(pools)}; centre-pool distance min {c[0]:.1f} median {c[len(c)//2]:.1f} max {c[-1]:.1f}; "
      f"at their edge order spot (<= 2.5 yd, the spot stands 2.5 yd inside the floor's edge): {at}")
