#!/usr/bin/env -S uv run --script
"""The tank's median place per 10 s of every gather of every key in a bots-events archive, beside the place its log fights that gather.

gather-places.py DB UNTIL_S PLACES.txt   (PLACES.txt: lines `stand chain N tank X Y Z`)"""
import json, math, sqlite3, statistics, sys

db, until, places = sqlite3.connect(sys.argv[1]), float(sys.argv[2]), {}
for line in open(sys.argv[3]):
    f = line.split()
    if f[:2] == ["stand", "chain"]:
        places[int(f[2])] = (float(f[4]), float(f[5]))
for run, inst, t0 in db.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
    tank = db.execute("select k.guid from keystone_member k where k.keystone_run=? and k.role in ('tank','Tank')", (run,)).fetchone()
    if not tank:
        continue
    samples = [((t - t0) / 1000, x / 100, y / 100, fl) for t, x, y, fl in db.execute(
        "select t,x,y,flags from member_sample where guid=? and t between ? and ? order by t", (tank[0], t0, t0 + until * 1000))]
    fights = []
    for t, payload in db.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='chain' and t between ? and ? order by t",
                                 (inst, t0, t0 + until * 1000)):
        p = json.loads(payload)
        if p.get("result") in ("to_place", "place_dropped", "stand_moved", "stand", "stood", "collapse", "ended", "end"):
            fights.append(((t - t0) / 1000, p.get("result"), p.get("chain"), round(p.get("x") or 0), round(p.get("y") or 0), p.get("why")))
    print(f"== key {run} (instance {inst})")
    print("   chain rows:", *(f"{t:.0f}s {r} {c} ({x},{y}) {w or ''}" for t, r, c, x, y, w in fights), sep="\n     ")
    row = []
    for b in range(0, int(until), 10):
        s = [q for q in samples if b <= q[0] < b + 10]
        if not s:
            continue
        x, y = statistics.median(q[1] for q in s), statistics.median(q[2] for q in s)
        c, d = min(((c, math.hypot(x - px, y - py)) for c, (px, py) in places.items()), key=lambda e: e[1])
        row.append(f"{b}:({x:.0f},{y:.0f})" + (f"={c}+{d:.0f}" if d < 60 else ""))
    print("   " + " ".join(row))
