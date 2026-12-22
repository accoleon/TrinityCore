#!/usr/bin/env python3
"""leastbad.py DIR: every least-bad drop of a mark at Nalorakk: whether its spot lies in the strike of an earlier Echo (8 yd: 6.5 and the body's 1.5), and
how many spots in the bearer's reach (rings of 3 to 24 yd, the chooser's own) hit nobody: 8 yd from every Echo and every member's place, on the floor.
Echo places from the drops of the pull not older than two Furies; a member's place is its own spot while it bears a mark."""
import sys, math, collections as C
sys.path.insert(0, __file__.rsplit("/", 1)[0])
from ours import load, role
d = sys.argv[1]; run = int(open(d + "/run.txt").read()); FURY = [55 + 65 * i for i in range(12)]; tot = C.Counter()
for p in load(d + "/bots-events.sqlite", run, "Nalorakk", ("Combat.avoid", "Combat.encounter", "Combat.damage", "Combat.death")):
    drops, spots, pos = [], {}, {}
    for t, g, f, ty, x, y, v in p["ev"]:
        if x: pos[g] = (t, x, y)
        w = v.get("what")
        if w == "carried_end": drops.append((t, x, y)); spots.pop(g, None)
        elif w == "carried": spots[g] = (v["spot_x"], v["spot_y"])
        if w != "carried_least_bad": continue
        echoes = [(a, b) for s, a, b in drops if s < t - 0.5 and sum(s < q + 8 <= t + 0 for q in FURY) < 2]
        others = [spots.get(o, pos[o][1:]) for o in pos if o != g and t - pos[o][0] < 5]
        left = next((u["remaining_ms"] for q, h, _, _, _, _, u in p["ev"] if h == g and q >= t and u.get("what") == "carried"), 0) / 1000
        way = max(1.0, 7.0 * (left - 0.25)); near = lambda a, b, l: min([math.hypot(a - c, b - e) for c, e in l] or [99])
        sx, sy = v["spot_x"], v["spot_y"]; n = 0
        for r in range(3, 25, 3):
            for i in range(24):
                a, b = x + r * math.cos(i * math.pi / 12), y + r * math.sin(i * math.pi / 12)
                n += r <= way and math.hypot(a - 4992, b + 4850) < 28 and near(a, b, echoes) > 8 and near(a, b, others) > 8
        inside = near(sx, sy, echoes) <= 8; tot[(inside, n > 0)] += 1
        print(p["tag"], f"{t:6.1f} s", role(p, g), f"left {left:.1f} s, spot {near(sx, sy, echoes):4.1f} yd from an Echo, {near(sx, sy, others):4.1f} from a member; hit-free spots in reach {n}")
print({f"in an Echo's strike {a}, a hit-free spot in reach {b}": n for (a, b), n in tot.items()})
