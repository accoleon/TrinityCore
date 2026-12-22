"""reach.py: the share of the rows' raw damage that reaches a member's health: the seeds against what the segments show, and the seconds the seed should stand for (the mean error of the next segment, seconds as weight)."""
import json, sqlite3
from lib import *
RUNS = {"hc": (3, 4, 5), "hl": (3, 4, 5, 6, 7), "hn": (3, 5), "hr12": (6, 7), "hr3": (9,), "hs": (3, 4), "p3": (2,), "p4": (3,)}; Q = collections.defaultdict(list)
for k, rs in RUNS.items():
    c = sqlite3.connect(f"file:{TMP}/{k}.sqlite?mode=ro", uri=True)
    for r in rs:
        for p, in c.execute("select payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' and payload like '%\"result\":\"learn\"%' order by id", (r,)): p = json.loads(p); Q[k, r, p["group"]].append(p)
for a, b, seed in (("tank_lost", "tank_proj_raw", .28), ("other_lost", "other_proj_raw", 1.0)):
    v = [(p[a] / p[b], p["seconds"], p["creatures_mean"], i) for x in Q.values() for i, p in enumerate(x) if p[b] > 0 and p["seconds"] >= 20]
    for nm, s in (("all", lambda x: 1), ("a party's first", lambda x: x[3] == 0), ("under 4 creatures", lambda x: x[2] < 4), ("4-7", lambda x: 4 <= x[2] < 7), ("7 and more", lambda x: x[2] >= 7)): w = [x for x in v if s(x)]; print(a, nm, len(w), "10/50/90 %", [round(x, 2) for x in q([x[0] for x in w], .1, .5, .9)], "by seconds", round(sum(x[0] * x[1] for x in w) / sum(x[1] for x in w), 3))
    for sd in ((.28, .32, .36, .4) if seed < 1 else (.9, 1.0)):
        o = []
        for w0 in (20, 60, 120, 300, 1e9):
            e = t = 0
            for x in Q.values():
                val, w = sd, w0
                for p in x:
                    if p[b] <= 0 or p[a] <= 0: continue
                    z = min(3, max(.02, p[a] / p[b])); e += abs(z - val) * p["seconds"]; t += p["seconds"]; val = (val * w + z * p["seconds"]) / (w + p["seconds"]); w = max(w0, min(120, w + p["seconds"])) if w0 > 120 else min(120, w + p["seconds"])
            o.append(f"{w0:.0f}: {e / t:.3f}")
        print("   seed", sd, "standing for s ->", " | ".join(o))
