#!/usr/bin/env python3
"""A party's target orders, priority enemy, stand and burst rows round the first Spirit of Hunger: orders.py ARCHIVE SUFFIX FROM TO (s round its first hit)."""
import json
import sqlite3
import sys

db, suffix, lo, hi = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
con = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True)
for run, inst, start, kid in con.execute("select run_id, instance_id, started_ms, id from keystone_run").fetchall():
    who = dict(con.execute("select guid, name from keystone_member where keystone_run=?", (kid,)))
    if not all(n.lower().endswith(suffix) for n in who.values()):
        continue
    spec = dict(con.execute("select guid, spec from keystone_member where keystone_run=?", (kid,)))
    names = dict(con.execute("select id, name from unit"))
    zero = con.execute("select min(t) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and u.entry=245855 and t>=?", (run, inst, start)).fetchone()[0]
    print(f"party {suffix}: Spirit first hit at {(zero - start) / 1000:.1f} s of the key")
    want = ("priority_enemy", "burst_window", "stand", "stand_focus", "order", "chain", "stand_reason", "wipe", "died")
    for t, g, f, ty, p in con.execute("select t, guid, feature, type, payload from event_row where run_id=? and t between ? and ? and (instance_id=? or guid in (%s)) order by t"
                                      % ",".join(map(str, who)), (run, zero + int(lo * 1000), zero + int(hi * 1000), inst)):
        if ty not in want:
            continue
        d = json.loads(p)
        if ty == "order" and (d.get("kind") not in ("target", "burst")):
            continue
        d = {k: v for k, v in d.items() if k not in ("instance_id", "party", "group", "id", "map") and v not in ("", None, 0, False)}
        print(f"{(t - zero) / 1000:+6.1f} {spec.get(g, '')} {ty}: " + " ".join(f"{k}={v}" for k, v in d.items())[:260])
