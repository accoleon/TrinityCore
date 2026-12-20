#!/usr/bin/env python3
"""Each off-route kill of a run: the pull that committed it (picker, pull head, seconds from the timer start) or none
(a creature that joined the fight on its own), and the nearest gate use before it.
usage: offroute.py EVENTS.sqlite RUN_ID ROUTE.tsv INSTANCE"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, inst = int(sys.argv[2]), int(sys.argv[4])
route = {int(l.split()[1]) for l in open(sys.argv[3])}
rows = [(t, ty, json.loads(p)) for t, ty, p in db.execute(
    "select t, type, payload from event where run_id=? and subsystem='Group' and feature in ('pull','run','gate') "
    "and json_extract(payload,'$.instance_id')=? order by id", (run, inst))]
t0 = next(t - p.get("elapsed_ms", 0) for t, ty, p in rows if ty == "keystone" and p.get("result") == "running")
pulls = [(t, p) for t, ty, p in rows if ty == "pull" and p.get("result") == "pulling"]
uses = [(t, p) for t, ty, p in rows if ty == "use" and p.get("result") == "used"]
by = {}
for t, ty, p in rows:
    if ty != "kill" or not p.get("spawn_id") or p["spawn_id"] in route or p["entry"] in (241812, 244100, 246404):
        continue
    sp = str(p["spawn_id"])
    pk = [(tt, pp) for tt, pp in pulls if tt <= t and sp in (pp.get("pack_spawns") or "").split(",")]
    use = [(tt, pp) for tt, pp in uses if tt <= t]
    src = f'{pk[-1][1]["picker"]} pull of {pk[-1][1]["name"]} at {(pk[-1][0] - t0) / 1000:.0f} s' if pk else "no committed pack"
    last_use = f'last gate use {use[-1][1].get("use_entry")} at {(use[-1][0] - t0) / 1000:.0f} s' if use else ""
    print(f'{(t - t0) / 1000:7.1f} s  {p["name"]:<22} spawn {p["spawn_id"]}  <- {src}; {last_use}')
    by[src.split(" pull")[0]] = by.get(src.split(" pull")[0], 0) + 1
print(by)
