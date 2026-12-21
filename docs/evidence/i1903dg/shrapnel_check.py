#!/usr/bin/env python3
"""Fiery Shrapnel 1301619 on our side: per burst (one monk's hits within 0.25 s) the secondary hit over the primary hit,
both non-critical, against the script's 0.42 * sqrt(5/others) above 5 others (1.0 share would be the old full damage).
usage: shrapnel_check.py DB RUN"""
import json, math, sqlite3, sys
from collections import defaultdict
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = c.execute("select guid, t, payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='done' "
                 "and json_extract(payload,'$.spell')=1301619 order by guid, t", (run,)).fetchall()
bursts, last = [], {}
for g, t, p in rows:
    d = json.loads(p)
    if g not in last or t - last[g] > 250:
        bursts.append([])
    last[g] = t
    bursts[-1].append(d)
n = 0
dev = []
print("hits\tothers\tprimary\tsecondary\tmeasured\texpected")
for b in bursts:
    nc = [d for d in b if not d.get("crit")]
    if len(b) < 2 or len(nc) < 2:
        continue
    amts = sorted(d["amount"] for d in nc)
    prim, sec = amts[-1], amts[0]
    others = len(b) - 1
    exp = 0.42 * (math.sqrt(5 / others) if others > 5 else 1.0)
    meas = sec / prim
    if meas > 0.95:   # the primary was a critical hit: only secondaries are left
        continue
    dev.append(meas / exp)
    n += 1
    if n <= 25:
        print(f"{len(b)}\t{others}\t{prim}\t{sec}\t{meas:.3f}\t{exp:.3f}")
dev.sort()
if dev:
    print(f"bursts {len(dev)}: measured/expected median {dev[len(dev)//2]:.3f}, min {dev[0]:.3f}, max {dev[-1]:.3f}")
