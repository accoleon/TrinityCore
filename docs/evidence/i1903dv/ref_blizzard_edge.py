#!/usr/bin/env python3
"""Circle that best separates the positions of players with Blizzard's Wrath 1236289 from those without: ref_blizzard_edge.py POS_DIR"""
import glob, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_geometry import Run, dist
import math
ins, outs = [], []     # in the blizzard, out of it
for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
    r = Run(f); iv = {}; open_ = {}
    for e in r.ev:
        if e["dt"] == "DebuffsF" and e.get("abilityGameID") == 1236289:
            if e["type"] == "applydebuff": open_[e["targetID"]] = r.t(e)
            elif e["type"] == "removedebuff" and e["targetID"] in open_: iv.setdefault(e["targetID"], []).append((open_.pop(e["targetID"]), r.t(e)))
    for p in r.players:
        for x in r.pos[(p, 0)]:
            if not 5 < x[0] < r.len: continue
            w = iv.get(p, [])
            if any(a + .15 < x[0] < b - .15 for a, b in w): ins.append((x[1], x[2], r.lvl, x[0]))
            elif not any(a - .8 < x[0] < b + .8 for a, b in w): outs.append((x[1], x[2], r.lvl, x[0]))
print("samples in", len(ins), "out", len(outs)); outs_u = sorted({(round(a, 1), round(b, 1)) for a, b, *_ in outs})
print("in:", sorted((round(a, 1), round(b, 1), l) for a, b, l, _ in ins))
print("out extremes x", outs_u[0], outs_u[-1], "y", min(outs_u, key=lambda p: p[1]), max(outs_u, key=lambda p: p[1]))
best = []
for cx10 in range(45700, 46051, 5):
    for cy10 in range(-52250, -51949, 5):
        c = (cx10 / 10, cy10 / 10)
        di = sorted(dist(p, c) for p in ins)
        far = [dist(p, c) for p in outs_u]
        for rr in range(200, 360, 5):
            R = rr / 10
            bad = 4 * sum(1 for d in di if d < R) / len(di) + sum(1 for d in far if d > R) / len(far) * 20
            best.append((bad, c, R))
best.sort(); print("best circles (weighted error, centre, radius):", best[:6])
_, c, R = best[0]
print("in the aura inside the circle:", [(p, round(dist(p, c), 1)) for p in ins if dist(p, c) < R]); print("out of the aura beyond it:", sorted({(round(p[0], 1), round(p[1], 1), p[2], round(dist(p, c), 1)) for p in outs if dist(p, c) > R + .5}, key=lambda q: -q[3])[:15])
for a in range(0, 360, 15):
    s = [dist(p, c) for p in outs_u if abs((math.degrees(math.atan2(p[1] - c[1], p[0] - c[0])) - a + 180) % 360 - 180) < 7.5]
    t = [dist(p, c) for p in ins if abs((math.degrees(math.atan2(p[1] - c[1], p[0] - c[0])) - a + 180) % 360 - 180) < 7.5]
    print("  bearing %3d: farthest without %.1f, nearest with %s" % (a, max(s, default=0), round(min(t), 1) if t else "-"))
print("per 3 yd of world x: out-of-aura y extremes (south, north) with sample counts; in-aura y north min / south max")
import collections
b = collections.defaultdict(list); q = collections.defaultdict(list)
for x, y in outs_u: b[int(x // 3 * 3)].append(y)
for x, y, *_ in ins: q[int(x // 3 * 3)].append(y)
for k in sorted(b):
    if 4530 < k < 4640:
        v = sorted(b[k]); n = [y for y in q.get(k, []) if y > -5210]; s = [y for y in q.get(k, []) if y < -5210]
        print("  x %d: out south %s north %s n %d | in north from %s, south to %s" % (k, v[:3], v[-3:], len(v), min(n, default="-"), max(s, default="-")))
