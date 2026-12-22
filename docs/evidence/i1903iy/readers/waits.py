"""Each pull: seconds a member's melee chase waited for a wandering creature (`wander_wait` rows within 1.5 s of each other are one wait), the longest wait, soak orders of the
Frozen Tempest that did not land, hits outside the eye, tornado touches with what the member was doing (movement owner of the last 2 s, yards from the nearest cast spot).
usage: waits.py DB RUN"""
import sys, os, collections as C, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter"):
    w = C.defaultdict(list); o = C.Counter(); out = C.Counter(); storms = C.defaultdict(set); touch = []
    for t, g, k, ty, x, y, d in p["ev"]:
        if t < 0 or t > p["len"] + 1: continue
        r = role(p, g)
        if k == "Combat.spacing" and d.get("what") == "wander_wait":
            if w[r] and t - w[r][-1][1] < 1.6: w[r][-1][1] = t
            else: w[r].append([t, t + .5])
        if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1297749: out[r] += 1
        if k == "Combat.encounter" and ty == "soak" and d.get("spell") == 1235656: o[d.get("why") or "issued"] += 1
        if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1235641:
            own = [e[6].get("owner") for e in p["ev"] if e[1] == g and e[2] == "Movement.owner" and e[3] == "claim" and t - 2 <= e[0] <= t]
            touch.append((round(t), r, round(100 * (d.get("damage") or 0) / 1.1e6), "own " + ",".join(sorted(set(own))) if own else "-"))
    print(f"== {p['tag']} {p['result']} {p['len']:.0f} s: waited", {r: "%.0f s (longest %.0f at %.0f)" % (sum(b - a for a, b in v), max(b - a for a, b in v), max(v, key=lambda z: z[1] - z[0])[0]) for r, v in w.items()},
          "| outside ticks", dict(out)); print("   touches", touch)
