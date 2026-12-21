#!/usr/bin/env python3
"""The gather's `Group.pull.secure` rows of the +24 parties' tanks (the walk stops to work a drawn creature that attacks
another member or that it holds by less than twice any other member's threat): per row the time from the chain's begin,
result, the creature and its victim, the tank's health.

Usage: secure.py DB RUN[,RUN...] [CHAIN=12]"""
import json, sqlite3, sys
from collections import Counter
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
runs = [int(x) for x in sys.argv[2].split(",")]
chain = int(sys.argv[3]) if len(sys.argv) > 3 else 12
q = con.execute
ROLE = {"Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
vict, res, n = Counter(), Counter(), 0
secs = []
for run in runs:
    for guid, name, beg in q("""select e.guid, b.name, e.t from event e join bot b on b.guid=e.guid where e.run_id=? and e.feature='pull'
            and e.type='chain' and json_extract(e.payload,'$.result')='begin' and json_extract(e.payload,'$.chain')=?""", (run, chain)).fetchall():
        if not name.startswith("Viadok"):
            continue
        st = q("""select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and t>=?
            and json_extract(payload,'$.result') in ('stand','wipe')""", (run, guid, beg)).fetchone()[0] or beg + 30000
        n += 1
        for t, p in q("""select t, payload from event where run_id=? and guid=? and feature='pull' and type='secure' and t between ? and ?""",
                      (run, guid, beg, st)):
            d = json.loads(p)
            res[d.get("result")] += 1
            if d.get("result") == "begin":
                v = d.get("victim") or "-"
                vict[(d.get("name"), "tank" if v == name else (ROLE.get(v[:-2], v) if v != "-" else "-"))] += 1
            else:
                secs.append(d.get("seconds", 0))
print(f"chain {chain}: {n} tanks; secure rows {dict(res)}; stopped seconds total {sum(secs):.1f} ({sum(secs) / max(1, n):.1f}/party)")
for k, v in vict.most_common():
    print(f"  begin on {k[0]} attacking {k[1]}: {v}")
