#!/usr/bin/env python3
"""Item 1285: one party's rows from a slice bots-events SQLite after a trigger time.

usage: case-rows.py <sqlite> <group> [--since-ms T] [--until-ms T]
Prints, by time (s after --since-ms): Group.follow.unstick, Group.follow.stop phase=none (first per bot, then every 60 s),
Travel.navlink approach / cross on links 13 and 14, Group.lead.regroup (hold use_link, and every gave_up / extended),
Combat.death.died / revived; then per follower the first time it stood within 30 yd of its anchor (Group.follow rows'
anchor_yd) from 5 s after --since-ms (the placement's own teleport rows come first).
"""
import json, sqlite3, sys

db, group = sys.argv[1], sys.argv[2]
args = sys.argv[3:]
since = int(args[args.index("--since-ms") + 1]) if "--since-ms" in args else 0
until = int(args[args.index("--until-ms") + 1]) if "--until-ms" in args else 1 << 62
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("SELECT guid, name FROM bot")}
mem = {r[0] for r in c.execute("SELECT DISTINCT guid FROM event WHERE t>=? AND json_extract(payload,'$.group')=?", (since - 3600000, group)) if r[0] is not None}
rows = c.execute("SELECT t, guid, subsystem||'.'||feature||'.'||type, x, y, z, payload FROM event WHERE t>=? AND t<? AND guid IN (%s) "
                 "ORDER BY t" % ",".join(str(g) for g in mem), (since, until)).fetchall()
lastnone = {}
near = {}
keep = ("Travel.navlink.approach", "Travel.navlink.cross", "Group.follow.unstick", "Combat.death.died", "Combat.death.revived")
for t, g, kind, x, y, z, p in rows:
    d = json.loads(p)
    s = (t - since) / 1000.0
    who = names.get(g, g)
    pos = f"({x:.1f}, {y:.1f}, {z:.1f})" if x is not None else ""
    if kind in keep:
        if kind.startswith("Travel.navlink") and d.get("link") not in (13, 14):
            continue
        f = {k: d[k] for k in ("link", "result", "reason", "why", "mode", "teleported", "anchor_yd", "hold_ms", "long_walk",
                               "own_path_type", "own_gap", "far_gap", "to_mouth", "anchor_path_type", "anchor_path_polys",
                               "anchor_path_door", "slot_path_type", "goal_yd", "best_yd") if k in d}
        print(f"{s:8.1f} {who:8s} {kind} {pos} {json.dumps(f)}")
    elif kind == "Group.lead.regroup" and (d.get("hold") == "use_link" or d.get("result") in ("gave_up", "extended")):
        f = {k: d[k] for k in ("result", "hold", "near", "members", "why", "straggler", "straggler_yd", "approaching", "gaining",
                               "held_s", "walker", "walker_yd") if k in d}
        print(f"{s:8.1f} {who:8s} {kind} {pos} {json.dumps(f)}")
    elif kind == "Group.follow.stop" and d.get("phase") == "none":
        if g not in lastnone or t - lastnone[g] >= 60000:
            lastnone[g] = t
            f = {k: d[k] for k in ("anchor_yd", "to_anchor", "kept", "cut", "anchor_path_type", "anchor_path_polys",
                                   "anchor_path_door", "anchor_path_end_z", "fails") if k in d}
            print(f"{s:8.1f} {who:8s} {kind} none {pos} {json.dumps(f)}")
    if kind.startswith("Group.follow") and "anchor_yd" in d and g not in near and d["anchor_yd"] <= 30.0 and t >= since + 5000 \
            and not names.get(g, "").startswith("Cotank"):
        near[g] = s
print("first within 30 yd of the anchor (Group.follow rows):",
      {names.get(g, g): near.get(g) for g in mem if not names.get(g, "").startswith("Cotank")})
# Positions: each follower row with a position against the tank's row nearest in time (within 3 s).
import bisect
tank = [g for g in mem if names.get(g, "").startswith("Cotank")]
if tank:
    tp = [(t, x, y, z) for t, g, k, x, y, z, p in rows if g == tank[0] and x is not None]
    tt = [r[0] for r in tp]
    first = {}
    for t, g, k, x, y, z, p in rows:
        if g == tank[0] or x is None or g in first or not tt or t < since + 5000:
            continue
        i = bisect.bisect_left(tt, t)
        best = min((j for j in (i - 1, i) if 0 <= j < len(tt)), key=lambda j: abs(tt[j] - t))
        if abs(tt[best] - t) > 3000:
            continue
        _, ax, ay, az = tp[best]
        if ((x - ax) ** 2 + (y - ay) ** 2 + (z - az) ** 2) ** 0.5 <= 30.0:
            first[g] = (t - since) / 1000.0
    print("first within 30 yd of the tank (row positions, tank row within 3 s):",
          {names.get(g, g): first.get(g) for g in mem if g != tank[0]})
