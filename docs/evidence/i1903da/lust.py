#!/usr/bin/env python3
"""Each party's keystone lust (Combat.controller.keystone_lust, Combat.rotation.lust_order) against its first gather's stand
(chain 12 `stand` row): seconds from the stand, where it qualified (`at`), its route pull. Usage: lust.py DB RUN"""
import json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
stand = {}
for g, t in c.execute("select guid,t from event where run_id=? and type='chain' and json_extract(payload,'$.result')='stand' and json_extract(payload,'$.chain')=12 order by t", (run,)):
    stand.setdefault(names.get(g, "??")[-2:], t)
rows = {}
for g, t, ty, p in c.execute("select guid,t,type,payload from event where run_id=? and type in ('keystone_lust','lust_order') order by t", (run,)):
    rows.setdefault(names.get(g, "??")[-2:], []).append((t, ty, json.loads(p)))
at_stand = 0
for sfx in sorted(stand):
    st = stand[sfx]
    ev = rows.get(sfx, [])
    order = next((t for t, ty, _ in ev if ty == "lust_order"), None)
    q = next((d for t, ty, d in ev if ty == "keystone_lust"), {})
    s = (order - st) / 1000 if order else None
    if s is not None and -5 <= s <= 30:
        at_stand += 1
    print(f"{sfx}: Bloodlust ordered {'-' if s is None else f'{s:+.1f} s'} from the first stand; qualified at {q.get('at', '-')} (route pull {q.get('route_pull', '-')})")
print(f"Bloodlust within -5..+30 s of the first stand: {at_stand} of {len(stand)} parties")
