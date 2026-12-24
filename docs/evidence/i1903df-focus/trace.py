#!/usr/bin/env python3
"""One member's targets, orders, moves and casts round the first Spirit of Hunger: trace.py ARCHIVE SUFFIX SPEC_ID FROM TO (s round its first hit)."""
import json
import sqlite3
import sys

db, suffix, spec, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
con = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True)
for run, inst, start, kid in con.execute("select run_id, instance_id, started_ms, id from keystone_run").fetchall():
    who = con.execute("select guid, name, spec from keystone_member where keystone_run=?", (kid,)).fetchall()
    if not all(n.lower().endswith(suffix) for _, n, _ in who):
        continue
    guid = next(g for g, _, s in who if s == spec)
    zero = con.execute("select min(t) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and u.entry=245855 and t>=?", (run, inst, start)).fetchone()[0]
    last, n = None, 0
    for t, f, ty, x, y, p in con.execute("select t, feature, type, x, y, payload from event_row where run_id=? and guid=? and t between ? and ? order by t",
                                         (run, guid, zero + int(lo * 1000), zero + int(hi * 1000))):
        d = json.loads(p)
        if ty in ("cast_verified", "learn_cast", "aura", "projection", "stand_reason"):
            continue
        d = {k: v for k, v in d.items() if k not in ("instance_id", "party", "group", "id", "map", "guid") and v not in ("", None, 0, False)}
        text = f"{f}/{ty} " + " ".join(f"{k}={v}" for k, v in d.items())[:190]
        key = (f, ty, d.get("what"), d.get("entry"), d.get("reason"))
        if key == last:
            n += 1
            continue
        if n:
            print(f"         ... {n} more")
        last, n = key, 0
        print(f"{(t - zero) / 1000:+6.1f} ({x or 0:.0f},{y or 0:.0f}) {text}")
