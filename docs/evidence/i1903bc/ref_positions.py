#!/usr/bin/env python3
"""The Hoardmonger's and the tank's positions over the reference pull (Warcraft Logs includeResources x/y), the boss's
casts, and the enemies the party fights in the boss window.

Usage: ref_positions.py ROOT CODE FIGHT FIGHT_START_MS WIN_FROM_S WIN_TO_S [--boss NAME]
Reads through tools/lib/wcl.py (cache $RUNTIME_ROOT/cache/warcraftlogs). Prints 2 s buckets of the boss's x/y (median of
the events in the bucket), the moves (a bucket more than 4 yd from the held spot), the hold time between moves, and the
enemy names damaged in the window with first/last hit times.
"""
import json
import os
import statistics
import sys
from pathlib import Path

root = Path(sys.argv[1])
sys.path.insert(0, str(root / "tools" / "lib"))
import wcl  # noqa: E402

code, fight, fstart = sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
wfrom, wto = float(sys.argv[5]), float(sys.argv[6])
boss = "The Hoardmonger"
cache = Path(os.environ.get("RUNTIME_ROOT", str(root.parent / "wowmidnight-runtime"))) / "cache" / "warcraftlogs"
w = wcl.Wcl(cache)
s0, s1 = fstart + int(wfrom * 1000), fstart + int(wto * 1000)


def events(data_type, hostility, expr):
    out, start = [], s0
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'filterExpression: "%s", includeResources: true, limit: 10000) { data nextPageTimestamp } } } }'
             % (code, data_type, hostility, fight, start, s1, expr.replace('"', '\\"')))
        e = w.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        start = e.get("nextPageTimestamp")
        if not start:
            return out


def t(e):
    return (e["timestamp"] - fstart) / 1000.0


taken = events("DamageTaken", "Enemies", 'target.name = "%s"' % boss)
pts = [(t(e), e["x"] / 100.0, e["y"] / 100.0) for e in taken if e.get("x") is not None and e.get("targetID") == taken[0]["targetID"]]
print("boss damage-taken events with x/y:", len(pts))
buckets = {}
for ts, x, y in pts:
    buckets.setdefault(int((ts - wfrom) // 2), []).append((x, y))
held, held_since, moves = None, None, []
print("\n  t(s)  rel   boss x      boss y     d_from_held")
for b in sorted(buckets):
    xs = [p[0] for p in buckets[b]]
    ys = [p[1] for p in buckets[b]]
    x, y = statistics.median(xs), statistics.median(ys)
    ts = wfrom + 2 * b
    d = 0.0 if held is None else ((x - held[0]) ** 2 + (y - held[1]) ** 2) ** 0.5
    mark = ""
    if held is None:
        held, held_since = (x, y), ts
    elif d > 4.0:
        moves.append((held_since, ts, d, held, (x, y)))
        mark = "  MOVE %.1f yd after %.0f s held" % (d, ts - held_since)
        held, held_since = (x, y), ts
    print("%6.0f %5.0f %9.1f %10.1f %7.1f%s" % (ts, ts - wfrom, x, y, d, mark))
print("\nmoves:", len(moves), "in", round(wto - wfrom), "s ->", round(len(moves) / ((wto - wfrom) / 60.0), 2), "per min")
holds = [m[1] - m[0] for m in moves]
if holds:
    print("hold before move: median %.0f s, min %.0f, max %.0f" % (statistics.median(holds), min(holds), max(holds)))
    print("move distance: median %.1f yd, min %.1f, max %.1f" % (statistics.median([m[2] for m in moves]), min(m[2] for m in moves), max(m[2] for m in moves)))

casts = events("Casts", "Enemies", 'source.name = "%s"' % boss)
print("\nboss casts with x/y (begincast and cast):")
names = {}
for e in casts:
    if e.get("x") is None:
        continue
    print("  %6.1f %-10s %8d  %8.1f %9.1f" % (t(e), e["type"], e["abilityGameID"], e["x"] / 100.0, e["y"] / 100.0))

done = events("DamageDone", "Friendlies", 'target.type = "NPC"')
first = {}
for e in done:
    tid = e.get("targetID")
    first.setdefault(tid, [t(e), t(e)])
    first[tid][1] = t(e)
q = '{ reportData { report(code: "%s") { masterData { actors(type: "NPC") { id name gameID } } } } }' % code
actors = {a["id"]: a for a in w.query(q)["reportData"]["report"]["masterData"]["actors"]}
print("\nenemies the party damaged in the window (actor id, name, npc id, first, last hit s):")
for tid, (a, b) in sorted(first.items(), key=lambda kv: kv[1][0]):
    act = actors.get(tid, {})
    print("  %5s %-28s %8s %7.1f %7.1f" % (tid, act.get("name", "?"), act.get("gameID", "?"), a, b))
