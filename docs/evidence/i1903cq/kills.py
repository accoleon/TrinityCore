#!/usr/bin/env python3
"""Creatures killed (Group.pull.kill) by stand +15 / +30 s of the first gather (chain 12) per party: DB RUN [--only SFX,...]."""
import json, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
only = set(sys.argv[sys.argv.index("--only") + 1].split(",")) if "--only" in sys.argv else None
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
stands = {}
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='chain' and json_extract(payload,'$.result')='stand' and json_extract(payload,'$.chain')=12 order by t", (run,)):
    grp = json.loads(p)["group"]
    stands.setdefault(grp, (t, names.get(g, "?")[6:]))
k15, k30 = [], []
for grp, (st, sfx) in sorted(stands.items(), key=lambda kv: kv[1][1]):
    if only and sfx not in only:
        continue
    ts = [t for (t,) in c.execute("select t from event where run_id=? and type='kill' and feature='pull' and json_extract(payload,'$.group')=? and t>=?", (run, grp, st - 30000))]
    a, b = sum(1 for t in ts if t <= st + 15000), sum(1 for t in ts if t <= st + 30000)
    k15.append(a); k30.append(b)
    print(sfx, a, b)
print("median killed by +15/+30 s:", statistics.median(k15) if k15 else "-", statistics.median(k30) if k30 else "-", "parties", len(k15))
