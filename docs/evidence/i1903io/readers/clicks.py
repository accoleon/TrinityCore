#!/usr/bin/env python3
"""Every Barrel of Apples use of a run: the spawn asked, where its user stood, the barrel nearest the asked one within 100 yd of the
user (what the travel hop clicked before it named the spawn), and the gate rows. usage: clicks.py <bots-events.sqlite> <run_id>"""
import json, math, sqlite3, sys
from clicks_places import BARRELS
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
t0 = db.execute("select started_ms from run where run_id=?", (run,)).fetchone()[0]
rows = db.execute("select t,guid,type,x,y,payload from event where run_id=? and feature='gate' and type in ('use','failed','done','again') order by t", (run,))
print("inst  sec  member  result    asked     yd to it  clicked by the old rule")
for t, guid, kind, x, y, p in rows:
    p = json.loads(p)
    s = (t - t0) / 1000
    if kind != 'use':
        print(f"{p['instance_id']:4} {s:6.0f} {guid:5}  gate {kind} {p.get('reason', '')} uses {p.get('uses', '-')} unused {p.get('unused', '-')}")
        continue
    if p['use_entry'] != 245716:
        continue
    a = BARRELS[p['spawn']]
    seen = [(math.dist(a, b), k) for k, b in BARRELS.items() if math.dist((x, y), b) <= 100]
    old = min(seen)[1] if seen else 'none'
    print(f"{p['instance_id']:4} {s:6.0f} {guid:5}   {p['result']:8} {p['spawn']}  {math.dist((x, y), a):6.1f}   {old}{'' if old == p['spawn'] else '  <- another barrel'}")
