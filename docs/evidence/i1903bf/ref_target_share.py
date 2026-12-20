#!/usr/bin/env python3
"""Damage the reference party does to each enemy over a window, in buckets, and per player (who hits the boss and who the
trash) through tools/lib/wcl.py (cached $RUNTIME_ROOT/cache/warcraftlogs).

Usage: ref_target_share.py CODE FIGHT WIN_FROM_S WIN_TO_S [BUCKET_S]
Times are seconds from the fight's start (the report's fight startTime)."""
import collections
import os
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl  # noqa: E402

code, fid, a, b = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
bucket = float(sys.argv[5]) if len(sys.argv) > 5 else 10.0
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime name keystoneLevel } masterData { actors { id name type subType petOwner gameID } } } } }' % code)["reportData"]["report"]
fight = next(f for f in rep["fights"] if f["id"] == fid)
t0 = fight["startTime"]
actors = {x["id"]: x for x in rep["masterData"]["actors"]}
owner = {x["id"]: x["petOwner"] for x in rep["masterData"]["actors"] if x.get("petOwner")}


def name(i):
    x = actors.get(i)
    return "?" if not x else (x["subType"] + "-" + x["name"] if x["type"] == "Player" else x["name"])


ev, start = [], t0 + int(a * 1000)
while True:
    q = ('{ reportData { report(code: "%s") { events(dataType: DamageDone, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, '
         'endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, start, t0 + int(b * 1000)))
    e = w.query(q)["reportData"]["report"]["events"]
    ev += e["data"]
    start = e.get("nextPageTimestamp")
    if not start:
        break
ev = [x for x in ev if x.get("type") == "damage" and x.get("targetID") in actors and actors[x["targetID"]]["type"] == "NPC"]
print(f"{code}#{fid} {fight['name']} +{fight.get('keystoneLevel')} window {a:.0f}-{b:.0f} s, {len(ev)} damage events")
targets = sorted({name(x["targetID"]) for x in ev})
print("\nshare of party damage per target, per %.0f s bucket (%% of the bucket)" % bucket)
print("  from  " + "  ".join(f"{t[:18]:>18}" for t in targets) + "      total")
by = collections.defaultdict(lambda: collections.Counter())
for x in ev:
    by[int(((x["timestamp"] - t0) / 1000 - a) // bucket)][name(x["targetID"])] += x.get("amount", 0) + x.get("absorbed", 0)
for k in sorted(by):
    tot = sum(by[k].values())
    print(f"{a + k * bucket:6.0f}  " + "  ".join(f"{100 * by[k][t] / tot:17.0f}%" for t in targets) + f"  {tot / 1e6:8.1f}M")
print("\nper player: share of own damage on the boss vs the trash (pets folded into their owner)")
pp = collections.defaultdict(collections.Counter)
for x in ev:
    src = owner.get(x["sourceID"], x["sourceID"])
    tgt = name(x["targetID"])
    pp[name(src)]["boss" if tgt == "The Hoardmonger" else "trash"] += x.get("amount", 0) + x.get("absorbed", 0)
for p, c in sorted(pp.items()):
    tot = sum(c.values())
    print(f"  {p:32} boss {100 * c['boss'] / tot:5.1f}%  trash {100 * c['trash'] / tot:5.1f}%  total {tot / 1e6:7.1f}M")
