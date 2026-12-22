"""steps.py: how far may one fight move a row? Every row replayed over its recorded fights from the seed: the error of the row before a fight against the fight's own rate (creature-seconds as weight), by the largest share one fight may take."""
import json, math, sqlite3
from lib import *
RUNS = {"hc": (3, 4, 5), "hl": (3, 4, 5, 6, 7), "hn": (3, 5), "hr12": (6, 7), "hr3": (9,), "hs": (3, 4), "p3": (2,), "p4": (3,)}; Q = collections.defaultdict(list)
for k, rs in RUNS.items():
    c = sqlite3.connect(f"file:{TMP}/{k}.sqlite?mode=ro", uri=True)
    for r in rs:
        for p, in c.execute("select payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' and payload like '%\"result\":\"incoming\"%' order by id", (r,)):
            p = json.loads(p); Q[k, p["entry"], p["key_level"]].append(p)
for nm, col in (("tank_dps", 0), ("other_dps", 1)):
    for cap in (0.0, .03, .05, .1, .15, .2, .3, .5, 1.0):
        err = wt = big = n = 0
        for (k, e, lv), v in Q.items():
            if e not in SEED or SEED[e][col] < 15e3: continue
            row, w = SEED[e][col] * mult(lv) / mult(24), 60.0
            for p in v:
                if p["creature_s"] < 3: continue
                err += abs(row - p[nm]) / (SEED[e][col] * mult(lv) / mult(24)) * p["creature_s"]; wt += p["creature_s"]; a = min(cap, p["creature_s"] / (w + p["creature_s"])); new = row + (p[nm] - row) * a; big += abs(new / row - 1) > .1; n += 1; row, w = new, min(600.0, w + p["creature_s"])
        print(f"{nm} largest share {cap:4.2f}: mean error {err / wt:.3f} of the seed, a fight moves the row more than 10 % in {100 * big / n:.0f} % of {n}")
