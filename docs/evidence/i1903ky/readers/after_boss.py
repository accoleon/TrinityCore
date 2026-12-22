#!/usr/bin/env python3
"""after_boss.py DB RUN GUIDE SUFFIX...: the creatures with a spawn a party engaged off the blood route over its whole key, and the route pulls it did not engage whole."""
import sys, json, sqlite3, re, collections as C
db, R, G = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot")); way = {}
for l in open(G):
    if m := re.match(r"route keystone/blood (\d+) spawn ([\d,]+)", l):
        for sp in m[2].split(","): way[int(sp)] = int(m[1])
for s in sys.argv[4:]:
    q = ",".join(str(g) for g, x in n.items() if x[-2:] == s); E = {}; t0 = None
    for t, f, ty, p in c.execute(f"select t,feature,type,payload from event where run_id=? and guid in ({q}) and ((feature='pull' and type='engaged') or (feature='run' and type='keystone')) order by t", (R,)):
        d = json.loads(p)
        if ty == "keystone": t0 = t0 or (t if d["result"] == "running" else None)
        elif t0 and d.get("spawn_id"): E.setdefault(d["spawn_id"], ((t - t0) / 1000, d["name"], d["entry"]))
    print(f"\n== {s}\n   off the route: " + "; ".join(f"{nm} {sp} @{t:.0f}" for sp, (t, nm, e) in E.items() if sp not in way and e not in (241812, 244100, 246404)))
    print("   not engaged: " + (", ".join(f"{sp} (pull {r})" for sp, r in way.items() if sp not in E) or "none"))
