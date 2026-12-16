#!/usr/bin/env python3
"""Per Coiling Ichor bearer (1290814): aura landing (order issued) -> first step, and the cast in progress."""
import json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
first = int(sys.argv[2]) if len(sys.argv) > 2 else 0
rows = db.execute("select id,t,guid,payload from event where subsystem='Group' and feature='controller' and type='order' order by id").fetchall()
seen = set(); out = []
for i, t, g, p in rows:
    d = json.loads(p)
    if d.get("spell") != 1290814 or d.get("state") != "issued" or d["cast_id"] in seen or i < first:
        continue
    seen.add(d["cast_id"])
    ev = db.execute("select t,payload from event where guid=? and t>=? and t<=? and subsystem='Combat' and feature='avoid' and type='hazard' order by id", (g, t, t + 13000)).fetchall()
    wait = move = None
    for et, ep in ev:
        e = json.loads(ep)
        if e.get("what") == "carried_wait_cast" and wait is None: wait = (et - t, e["spell"], e["left_ms"])
        if e.get("what") == "carried_move" and move is None: move = et - t
    out.append((i, d["bearer"], t, d["travel"], wait, move))
print("order_id\tbearer\taura->move ms\tcast in progress (spell,left ms)\ttravel yd")
for i, b, t, tr, w, m in out:
    print(f"{i}\t{b}\t{m}\t{w if w else 'none'}\t{tr:.1f}")
