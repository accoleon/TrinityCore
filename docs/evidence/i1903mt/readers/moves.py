"""moves.py PICKLES TREE: every order of the fight's patrol rule (stand patrol_moves/held/taken) with whether a fight was on: hits between the tank and
a creature within 3 s. Then what the corrected rule answers, and whether the patrol joined within 30 s of the order."""
import sys, math, collections as C
sys.path.insert(0, sys.argv[2] + "/docs/evidence/i1903mj/readers")
import mj
N = C.Counter()
for P in mj.load(sys.argv[1]):
    tank = [g for g, r in P["mem"].items() if r in mj.TANK][0]
    hits = [(e[0], e[4]) for e in P["ev"] if e[2] == "damage" and e[1] == tank and e[3] in ("done", "taken", "white")]
    ts = [h[0] for h in hits]
    joins = {(e[4].get("spawn_id"), round(e[0], 1)) for e in P["ev"] if e[2] == "pull" and e[3] == "engaged"}
    import bisect
    pos = [(e[0], e[5], e[6]) for e in P["ev"] if e[1] == tank and e[5]]
    pt = [p[0] for p in pos]
    for e in P["ev"]:
        d = e[4]
        if e[2] == "pull" and e[3] == "stand" and str(d.get("result")).startswith("patrol"):
            t = e[0]; n = bisect.bisect(ts, t + 3) - bisect.bisect(ts, t - 3)
            j = [round(q - t, 1) for s, q in joins if s == d["spawn_id"] and t <= q <= t + 30]
            a, b = pos[bisect.bisect(pt, t) - 1], pos[min(len(pos) - 1, bisect.bisect(pt, t + 5))]
            left = math.hypot(b[1] - d["x"], b[2] - d["y"]) if d["x"] else -1
            k = "fight" if n else "no fight"
            N[(k, d["result"])] += 1
            if j: N[(k, d["result"], "joined")] += 1
            print(P["s"], P["lv"], round(t, 1), k, d["result"], d["spawn_id"], "patrol at", round(d["patrol_yd"]), "in", round(d["patrol_sec"]), "s, spot", round(d["spot_yd"]), "yd, after 5 s", round(left), "yd left, planned", d["planned"], "joined", j)
for k, v in sorted(N.items(), key=str): print(v, *k)
