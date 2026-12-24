#!/usr/bin/env -S uv run --script
"""Per key and gather of the route: when the fight at its place began and ended, and how far the tank stood from the log's place.

gather-table.py DB UNTIL_S PLACES.txt   (PLACES.txt: lines `stand chain N tank X Y Z`)
The fight runs from the chain's `stand` row to the death of its last creature that was fighting then (`creature_combat`)."""
import json, math, sqlite3, statistics, sys

db, until, places = sqlite3.connect(sys.argv[1]), float(sys.argv[2]), {}
for line in open(sys.argv[3]):
    f = line.split()
    if f[:2] == ["stand", "chain"]:
        places[int(f[2])] = (float(f[4]), float(f[5]))
print("key chain  drawn  stand    end   at the stand  median  within 8 yd  first 20 s")
for run, inst, t0 in db.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
    tank = db.execute("select guid from keystone_member where keystone_run=? and role='tank'", (run,)).fetchone()[0]
    rows = [((t - t0) / 1000, json.loads(p)) for t, p in db.execute(
        "select t,payload from event_row where instance_id=? and feature='pull' and type='chain' and t between ? and ? order by t", (inst, t0, t0 + until * 1000))]
    for chain, (px, py) in places.items():
        begin = next((t for t, p in rows if p.get("chain") == chain and p["result"] == "begin"), None)
        stand = next((t for t, p in rows if p.get("chain") == chain and p["result"] == "stand"), None)
        if stand is None:
            if begin is not None:
                print(f"{run:3} {chain:5} {begin:6.0f}   none")
            continue
        ends = [(e - t0) / 1000 for e, in db.execute(
            "select end_ms from creature_combat where instance_id=? and begin_ms between ? and ? and end_ms>0", (inst, t0 + (begin or 0) * 1000, t0 + (stand + 5) * 1000))]
        end = min(max(ends, default=until), until)
        yd = [(t, math.hypot(x / 100 - px, y / 100 - py)) for t, x, y in db.execute(
            "select t,x,y from member_sample where guid=? and t between ? and ? order by t", (tank, t0 + stand * 1000, t0 + end * 1000))]
        early = [d for t, d in yd if t <= t0 + (stand + 20) * 1000]
        moved = next((p["result"] for t, p in rows if p.get("chain") == chain and p["result"] in ("to_place", "stand_moved", "place_dropped")), "-")
        print(f"{run:3} {chain:5} {begin or 0:6.0f} {stand:6.0f} {end:6.0f} {yd[0][1]:9.1f} yd {statistics.median(d for _, d in yd):7.1f} "
              f"{100 * sum(d <= 8 for _, d in yd) / len(yd):9.0f} % {statistics.median(early):9.1f}  {moved}")
