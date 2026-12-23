"""runback_replay.py PICKLES TREE: the four members of party ab on their run back after the wipe: their recorded places, the Spirit's walk, and the
order the corrected rule gives each second on that way (it walks 60 yd ahead at 7 yd/s, stands with a patrol within 19 yd of it on the way)."""
import sys, math
from patrol_replay import *
sys.path.insert(0, sys.argv[2] + "/docs/evidence/i1903mj/readers")
import mj
T = paths(sys.argv[2])[11000504]; REACH, SPEED = AGGRO + 3, 7.0
P = next(mj.load(sys.argv[1], ["ab"]))
O = [(t, x, y) for t, x, y in seen(P, 11000504, 384)]
for e in P["ev"]:
    d = e[4]
    if e[2] == "pull" and e[3] == "engaged" and d.get("spawn_id") == 11000504: print("engaged", round(e[0], 1), d.get("victim"), round(d["x"]), round(d["y"]))
print("places of the Spirit in the rows:", len(O), [(round(a), round(b), round(c)) for a, b, c in O[-4:]])
near = [o for o in O if o[0] > 300] or O[-6:]
ph = min((sum(math.hypot(*(a - b for a, b in zip(place(T, t + k * .5), (x, y)))) for t, x, y in near), k * .5) for k in range(int(T[-1][0] * 2)))
print("phase fits within", round(ph[0] / max(1, len(near)), 1), "yd"); ph = ph[1]
for g, r in P["mem"].items():
    if r in mj.TANK: continue
    W = [(e[0], e[5], e[6]) for e in P["ev"] if e[1] == g and e[5] and 368 <= e[0] <= 384.5]
    way = [(4340, -4939), (4337, -4976), (4330, -4998), (4322, -5038), (4322, -5045), (4343, -5069), (4346, -5083), (4336, -5130)]
    meet = lambda way, t: next((s / 2 for s in range(int(min(60, yards(way)) / SPEED * 2) + 1) if math.hypot(*(a - b for a, b in zip(along(way, s / 2 * SPEED), place(T, ph + t + s / 2)))) <= REACH), None)
    t, yd, held, log = 368.2, 0.0, 0.0, []
    while yd < yards(way) - 1 and t < 520:
        rest = [along(way, yd)] + [w for i, w in enumerate(way) if yards(way[:i + 1]) > yd]
        m = meet(rest, t); here = any(math.hypot(*(a - b for a, b in zip(rest[0], place(T, ph + t + q)))) <= REACH for q in range(9))
        a = "goes" if m is None or held >= 60 else "back" if here else "holds"
        if not log or log[-1][1] != a: log.append((round(t, 1), a, tuple(round(v) for v in rest[0])))
        if a == "goes": yd += SPEED / 2
        else:
            held += .5
            if a == "back": yd = max(0, yd - SPEED / 2)
        t += .5
    first = next((s for s, x, y in W if math.hypot(*(a - b for a, b in zip((x, y), place(T, ph + s)))) <= AGGRO), None)
    print(r, "recorded: within", AGGRO, "yd of the Spirit at", first and round(first, 1), "| order", log, "held", held, "at the route's end", round(t, 1))
