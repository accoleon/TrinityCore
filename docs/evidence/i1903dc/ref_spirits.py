#!/usr/bin/env python3
"""Spirit of Hunger 245855 in the stored Den of Nalorakk Mythic+ runs (tools/mplus-ref store, Warcraft Logs fight of each):
per Spirit unit, its first hit by the party (time, position from includeResources resourceActor 2 = the target), its
positions over its first 10 s of hits, its death, and the nearest world spawn of the entry (the slice's creature rows,
passed as SPAWNS: guid:x:y,...). Reads tools/lib/wcl.py (cached $RUNTIME_ROOT/cache/warcraftlogs).

Usage: ref_spirits.py SPAWNS [--until S]   (every stored den-of-nalorakk run, key order)"""
import json
import math
import os
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl  # noqa: E402

SPAWNS = [(g, float(x), float(y)) for g, x, y in (s.split(":") for s in sys.argv[1].split(","))]
UNTIL = float(sys.argv[sys.argv.index("--until") + 1]) if "--until" in sys.argv else 600.0
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
runs = [json.load(open(f)) for f in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json"))]
runs = sorted((d for d in runs if d.get("wcl", {}).get("status") == "matched"), key=lambda d: d["mythic_level"])


def events(code, fid, dtype, a, b, extra=""):
    out, start = [], a
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) '
             '{ data nextPageTimestamp } } } }' % (code, dtype, fid, start, b, extra))
        e = w.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        start = e.get("nextPageTimestamp")
        if not start:
            return out


def nearest(x, y):
    return min(((math.hypot(x - sx, y - sy), g) for g, sx, sy in SPAWNS))


summary = {}
for d in runs:
    code, fid = d["wcl"]["report"], d["wcl"]["fight"]
    rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime } masterData { actors { id name type gameID } } } } }' % code)["reportData"]["report"]
    f = next(f for f in rep["fights"] if f["id"] == fid)
    t0 = f["startTime"]
    end = min(f["endTime"], t0 + int(UNTIL * 1000))
    actors = {x["id"]: x for x in rep["masterData"]["actors"]}
    ids = [a for a, x in actors.items() if x.get("gameID") == 245855]
    if not ids:
        print(f"##### run {d['run_id']} +{d['mythic_level']}: no Spirit of Hunger actor")
        continue
    dmg = [x for x in events(code, fid, "DamageDone", t0, f["endTime"], ", hostilityType: Friendlies, includeResources: true")
           if x.get("type") == "damage" and x.get("targetID") in ids and x["timestamp"] <= end]
    deaths = [x for x in events(code, fid, "Deaths", t0, f["endTime"], ", hostilityType: Enemies") if x.get("targetID") in ids]
    units = {}
    for x in dmg:
        k = (x["targetID"], x.get("targetInstance", 0))
        s = (x["timestamp"] - t0) / 1000
        u = units.setdefault(k, dict(first=s, pos=[]))
        if x.get("resourceActor") == 2 and "x" in x and s - u["first"] <= 10:
            u["pos"].append((s, x["y"] / 100, -x["x"] / 100))  # Warcraft Logs x = -world y, y = world x
    died = {(x["targetID"], x.get("targetInstance", 0)): (x["timestamp"] - t0) / 1000 for x in deaths}
    print(f"##### run {d['run_id']} +{d['mythic_level']} ({code}#{fid}): {len(units)} Spirits hit by {UNTIL:.0f} s")
    for k, u in sorted(units.items(), key=lambda kv: kv[1]["first"]):
        if not u["pos"]:
            print(f"  #{k[1]:<2} first {u['first']:6.1f} s  no position")
            continue
        p0 = u["pos"][0]
        dist, g = nearest(p0[1], p0[2])
        xs = [p[1] for p in u["pos"]]
        ys = [p[2] for p in u["pos"]]
        span = math.hypot(max(xs) - min(xs), max(ys) - min(ys))
        dt = died.get(k)
        print(f"  #{k[1]:<2} first {u['first']:6.1f} s at ({p0[1]:7.1f},{p0[2]:8.1f})  nearest {g} {dist:5.1f} yd  "
              f"moved {span:4.1f} yd in 10 s  died {('%6.1f' % dt) if dt else '     -'}")
        summary.setdefault(g, []).append((d["mythic_level"], round(u["first"]), round(dist)))
print("##### per nearest spawn: runs (key, first hit s, distance yd)")
for g, v in sorted(summary.items()):
    print(f"  {g}: {len(v)} units  {v}")
