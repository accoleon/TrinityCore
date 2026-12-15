#!/usr/bin/env python3
"""Per player of a pull: seconds whose assist target is a Spawn of Vexhul (target.assist attack rows), the damage done
to the spawns, the active share (encounter_player), and the raid's damage per 10 s.
Usage: spawn_time.py <bots-events.sqlite> <encounter id>"""
import json, sqlite3, sys
from collections import defaultdict

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
enc = int(sys.argv[2])
t0, t1 = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
players = {g: (n, s, a, p) for g, n, s, a, p in db.execute(
    "select guid, name, spec, active_ms, present_ms from encounter_player where encounter=?", (enc,))}
SPAWN, TWINS = 264023, (257361, 257368)
on_spawn = defaultdict(float)
cur = {}
for g, t, payload in db.execute(
        "select guid, t, payload from event where subsystem='Combat' and feature='target' and type='assist' "
        "and t between ? and ? order by t", (t0, t1)):
    if g not in players:
        continue
    p = json.loads(payload)
    if p.get("what") != "attack":
        continue
    prev = cur.get(g)
    if prev and prev[1] == SPAWN:
        on_spawn[g] += (t - prev[0]) / 1000
    cur[g] = (t, p.get("entry"))
for g, (t, e) in cur.items():
    if e == SPAWN:
        on_spawn[g] += (t1 - t) / 1000
dmg = defaultdict(lambda: defaultdict(int))
bucket = defaultdict(int)
for g, t, payload in db.execute(
        "select guid, t, payload from event where subsystem='Combat' and feature='damage' and type='done' "
        "and t between ? and ?", (t0, t1)):
    if g not in players:
        continue
    p = json.loads(payload)
    e = p.get("target_entry")
    dmg[g][e] += p.get("amount", 0)
    if e in TWINS or e == SPAWN:
        bucket[(t - t0) // 10000 * 10] += p.get("amount", 0)
dur = (t1 - t0) / 1000
print(f"encounter {enc}: {dur:.1f} s")
print(f"{'player':14s} {'spec':>5s} {'active%':>7s} {'spawn_s':>8s} {'twins_k/s':>10s} {'spawn_M':>8s}")
for g, (n, s, a, pr) in sorted(players.items(), key=lambda x: -sum(dmg[x[0]][e] for e in TWINS)):
    print(f"{n:14s} {s:5d} {100*a/max(pr,1):7.1f} {on_spawn[g]:8.1f} {sum(dmg[g][e] for e in TWINS)/dur/1000:10.1f} {dmg[g][SPAWN]/1e6:8.2f}")
print("raid damage per 10 s window (M/s):", " ".join(f"{k}:{v/1e7:.2f}" for k, v in sorted(bucket.items())))
