#!/usr/bin/env python3
"""The carry lane's rows per party from a slice's telemetry database (`pull carry`, the carry_waits releases, the
carry_blocked walk ends, the engaged rows of a carried route pull's spawns while its boss waited) and The Hoardmonger's
kill time and deaths per instance.

Usage: carry_rows.py DB [SINCE_UTC_MS]"""
import json
import sqlite3
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2]) if len(sys.argv) > 2 else 0
CARRIED = {11000564: 13, 11000562: 13, 11000592: 13, 11000551: 14, 11000567: 14, 11000557: 14}
rows = db.execute("select t, type, payload from event where feature='pull' and t >= ? and type in "
                  "('carry','pull','walk_plan','engaged','route_pull') order by id", (since,)).fetchall()
parties = {}
for t, typ, payload in rows:
    p = json.loads(payload)
    g = p.get("instance_id")
    keep = (typ == "carry" and p.get("result") != "neighbour_waits_") \
        or (typ == "pull" and p.get("reason") == "carry_waits") \
        or (typ == "walk_plan" and p.get("why") == "carry_blocked") \
        or (typ == "engaged" and p.get("spawn_id") in CARRIED) \
        or (typ == "route_pull" and p.get("route_pull") in (12, 13, 14, 15))
    if keep:
        parties.setdefault(g, []).append((t, typ, p))
import datetime
for g in sorted(k for k in parties if k is not None):
    key = next((p.get("key_level") for _t, _typ, p in parties[g] if p.get("key_level") is not None), "?")
    print(f"##### instance {g} +{key}")
    for t, typ, p in parties[g]:
        ts = datetime.datetime.fromtimestamp(t / 1000).strftime("%H:%M:%S")
        p = {k: v for k, v in p.items() if k not in ("group", "instance_id", "guid")}
        if typ == "engaged":
            p = {k: p.get(k) for k in ("name", "spawn_id", "victim", "in_pack")}
            p["route_pull"] = CARRIED[p["spawn_id"]]
        print(f"  {ts} {typ:10} " + " ".join(f"{k}={round(v, 1) if isinstance(v, float) else v}" for k, v in p.items()))
