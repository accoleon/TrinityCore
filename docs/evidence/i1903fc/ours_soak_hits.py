#!/usr/bin/env python3
"""What hits a member of ours on its way to a mushroom (from its order to the touch): Bonespiked 1235405, slams 1234021 and 1235129, and how far
it stands from the healer and how long before the next bellow it touches it.  usage: ours_soak_hits.py DB:RUNS"""
import collections, json, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
import hoardlib as h
con, runs = h.connect(sys.argv[1]); hit = collections.Counter(); n = 0; far = []; soon = []
marks = ",".join(map(str, runs)); start = {}; pulls = h.pulls(con, runs); name = {b: (g, p) for p in pulls for b, g in p["names"].items()}
for t, p in con.execute(f"select t, payload from event where run_id in ({marks}) and feature='controller' and type='order' and payload like '%1234740%' order by t"):
    d = json.loads(p)
    if d["state"] == "issued": start[d["order_id"], d["bot"]] = t
    if d["state"] != "landed" or (d["order_id"], d["bot"]) not in start: continue
    q = next((q for q in pulls if d["bot"] in q["names"] and q["start"] <= t <= q["end"]), None)
    if not q: continue
    g = q["names"][d["bot"]]; a = start[d["order_id"], d["bot"]]; n += 1
    for u, x, y, _, e in h.rows(con, g, a, t, ["Combat.damage.taken"]):
        if e["spell"] in (1235405, 1234021, 1235129): hit[q["members"][g], e["spell"]] += 1
    healer = next((g2 for g2, s in q["members"].items() if s == "Resto"), None)
    pos = [con.execute("select x, y from event where guid=? and t<=? and x is not null order by t desc limit 1", (g2, t)).fetchone() for g2 in (g, healer)]
    if all(pos): far.append(math.dist(*pos))
far.sort(); print(f"{n} soaks; hits on the way {dict(hit) or 'none'}; distance to the healer at the touch: median {far[len(far)//2]:.0f}, 95th percentile {far[int(.95*len(far))]:.0f}, largest {far[-1]:.0f} yd (heals reach 40)")
