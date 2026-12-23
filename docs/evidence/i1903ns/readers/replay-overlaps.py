#!/usr/bin/env python3
"""Replays the boss overlaps of a bots-events archive: when the puller of this branch reaches each boss and what is left of the pack then.
usage: replay-overlaps.py EVENTS.sqlite RUN"""
import json, sqlite3, sys
TAUNT_YD, RUN_YD_S, PICK_S, STOP_PCT = 27.0, 7.0, 0.5, 45.0   # the taunt's draw range, the run speed, commit and plan, the draw's health stop
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
rows = [(t, json.loads(p)) for t, p in db.execute("select t, payload from event where run_id=? and type='leftover' order by t", (sys.argv[2],))]
by = {}
for t, d in rows:
    by.setdefault(d["instance_id"], []).append((t, d))
n = opens = 0
shares = []
print("inst t_ms          creat boss_yd tank% health_M loss_M/s was       walk_s strike_M share%  now")
for i, ev in sorted(by.items()):
    for k, (t, d) in enumerate(ev):
        if d["result"] != "overlap" or not d.get("boss"):
            continue
        n += 1
        end_t, end = ev[k + 1]
        # the loss rate: to the next health read of the same pack, or to its death
        nxt = next(((t2, d2) for t2, d2 in ev[k + 1:] if "health" in d2 and d2["result"] in ("overlap", "walk_on")), None)
        h = d["health"] / 1e6
        if end["result"] == "dead":
            rate = h / ((end_t - t) / 1000)
        elif nxt and nxt[0] - t < 40000:
            rate = max(0.0, h - nxt[1]["health"] / 1e6) / ((nxt[0] - t) / 1000)
        else:
            rate = h / d["proj_kill_s"] if d["proj_kill_s"] > 0 else 0.0
        walk = PICK_S + max(0.0, d["beside_yd"] - TAUNT_YD) / RUN_YD_S
        left = max(0.0, h - rate * walk)
        ok = d["tank_hp_pct"] >= STOP_PCT and left > 0
        opens += ok
        if ok:
            shares.append(100 * left / h)
        print(f"{i:4d} {t} {d['creatures']:5d} {d['beside_yd']:7.1f} {d['tank_hp_pct']:5.0f} {h:8.1f} {rate:8.2f} {end['result']:9s} {walk:6.1f} {left:8.1f} {100*left/h:5.0f}  {'opens' if ok else 'pack dead first' if left <= 0 else 'tank_health'}")
shares.sort()
print(f"{opens} of {n} open the boss with the pack alive; median {shares[len(shares)//2]:.0f}% of the health the overlap found is left")
