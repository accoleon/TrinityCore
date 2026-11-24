#!/usr/bin/env python3
"""Item 1184: steer legs by caller inside each approach hold window (hold -> go/abort/act/leave or the next 60 s).

usage: seesaw.py <events.sqlite> <since_ms> [name ...]
A see-saw is a caller=quest leg between two caller=approach legs while held (the step's own walk toward its point).
"""
import json, sqlite3, sys

db = sqlite3.connect(sys.argv[1])
since = int(sys.argv[2])
names = sys.argv[3:]
q = "select guid, name from bot" + (" where name in (%s)" % ",".join("?" * len(names)) if names else "")
tot = {"approach": 0, "quest": 0, "other": 0, "windows": 0, "seesaw": 0}
for guid, name in db.execute(q, names).fetchall():
    holds = db.execute("select t, type from event where guid=? and t>=? and feature='approach' and type in ('hold','go','abort','act','leave') order by t",
                       (guid, since)).fetchall()
    windows, start = [], None
    for t, ty in holds:
        if ty == 'hold' and start is None:
            start = t
        elif ty != 'hold' and start is not None:
            windows.append((start, t)); start = None
    if start is not None:
        windows.append((start, start + 60000))
    for a, b in windows:
        legs = [json.loads(p).get("caller", "?") for (p,) in db.execute(
            "select payload from event where guid=? and subsystem='Travel' and feature='steer' and type='leg' and t >= ? and t < ? order by t", (guid, a, b))]
        n = {"approach": legs.count("approach"), "quest": legs.count("quest")}
        n["other"] = len(legs) - n["approach"] - n["quest"]
        see = sum(1 for i in range(1, len(legs) - 1) if legs[i] == "quest" and "approach" in legs[:i] and "approach" in legs[i + 1:])
        print(f"{name} hold {a}..{b} ({(b - a) / 1000:.1f} s): approach={n['approach']} quest={n['quest']} other={n['other']} quest_between_approach={see}")
        for k in n: tot[k] += n[k]
        tot["windows"] += 1; tot["seesaw"] += see
print("total", json.dumps(tot))
