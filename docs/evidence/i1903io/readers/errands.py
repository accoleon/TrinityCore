#!/usr/bin/env python3
"""Every order to a Barrel of Apples: where its member stood, the barrel the old rule took from there (nearest the asked one within
100 yd of the member), whether that one was used by then, and the end. usage: errands.py <bots-events.sqlite> <run_id>"""
import json, math, sqlite3, sys
from clicks_places import BARRELS
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
t0 = db.execute("select started_ms from run where run_id=?", (run,)).fetchone()[0]
rows = [(t, g, k, x, y, json.loads(p)) for t, g, k, x, y, p in db.execute(
    "select t,guid,type,x,y,payload from event where run_id=? and feature='gate' and type in ('use','errand') order by t", (run,))]
used = {(p['instance_id'], p['spawn']): t for t, g, k, x, y, p in rows if k == 'use' and p['result'] == 'used'}
print("inst  sec  member  asked     yd   the old rule's barrel        used in the end after, s")
for t, g, k, x, y, p in rows:
    if k != 'errand' or p['use_entry'] != 245716:
        continue
    i, a = p['instance_id'], p['spawn']
    seen = [(math.dist(BARRELS[a], b), s) for s, b in BARRELS.items() if math.dist((x, y), b) <= 100]
    old = min(seen)[1] if seen else None
    note = 'none in reach' if old is None else 'the same' if old == a else f"{old} {'USED' if used.get((i, old), 1e18) <= t else 'unused'}"
    end = [u for u, g2, k2, _, _, q in rows if k2 == 'use' and g2 == g and u >= t and q['spawn'] == a and q['instance_id'] == i]
    print(f"{i:4} {(t-t0)/1000:5.0f} {g:5}   {a} {p['yd']:6.1f}  {note:26} {'%.0f' % ((end[0]-t)/1000) if end else 'order ended before the use'}")
