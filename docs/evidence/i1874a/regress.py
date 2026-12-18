#!/usr/bin/env python3
"""Regression counts from a bots-events.sqlite over a time window.

usage: regress.py <sqlite> <run_id> <from_epoch_ms> <to_epoch_ms>
Prints Guide.quest.turned_in and Guide.step.stuck per hour (and distinct bots), Pool.park.parked per hour,
and Group.pull.kill / Group.pull.pull per run group with its map.
"""
import json, sqlite3, sys

db, run, t0, t1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
hours = (t1 - t0) / 3600000.0
q = "SELECT count(*), count(DISTINCT guid) FROM event WHERE run_id=? AND subsystem=? AND feature=? AND type=? AND t>=? AND t<?"
for kind in (("Guide", "quest", "turned_in"), ("Guide", "step", "stuck"), ("Pool", "park", "parked"), ("Guide", "quest", "accepted")):
    n, bots = con.execute(q, (run, *kind, t0, t1)).fetchone()
    print(f"{'.'.join(kind)}\t{n}\t{n / hours:.1f}/h\t{bots} bots")
groups = {}
for typ in ("kill", "pull"):
    for m, p in con.execute("SELECT map, payload FROM event WHERE run_id=? AND subsystem='Group' AND feature='pull' AND type=? AND t>=? AND t<?",
                            (run, typ, t0, t1)):
        g = json.loads(p).get("group", "?")
        groups.setdefault((m, g), {"kill": 0, "pull": 0})[typ] += 1
print("map\tgroup\tpulls\tkills")
for (m, g), c in sorted(groups.items()):
    print(f"{m}\t{g}\t{c['pull']}\t{c['kill']}")
