#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Per enemy unit of the reference Mythic+ fight (Rq8vjW6TXLaMwYPA#1): its entry, its first damage taken (time and position,
from the players' damage events with includeResources, resourceActor 2 = the target) and its death time. Output: JSON lines."""
import json, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl as wcllib

CODE, FID = "Rq8vjW6TXLaMwYPA", 1

class W(wcllib.GuardedWcl):
    error = RuntimeError
    budget_error = RuntimeError

w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
f = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (CODE, FID))["fights"][0]
actors = {a["id"]: a for a in rep('{ reportData { report(code: "%s") { masterData { actors { id gameID name type subType petOwner } } } } }' % CODE)["masterData"]["actors"]}
def paged(dt, extra):
    out, start = [], f["startTime"]
    while start:
        e = rep('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
                % (CODE, dt, FID, start, f["endTime"], extra))["events"]
        out += e["data"]; start = e.get("nextPageTimestamp")
    return out
dmg = paged("DamageDone", ", hostilityType: Friendlies, includeResources: true")
deaths = paged("Deaths", ", hostilityType: Enemies")
units = {}
for e in dmg:
    tid = e.get("targetID"); a = actors.get(tid)
    if not a or a.get("type") != "NPC": continue
    k = (tid, e.get("targetInstance", 0))
    u = units.setdefault(k, dict(actor=tid, inst=k[1], entry=a["gameID"], name=a["name"], pos=[]))
    if e.get("resourceActor") == 2 and "x" in e and len(u["pos"]) < 5:
        u["pos"].append(((e["timestamp"] - f["startTime"]) / 1000, e["x"] / 100, e["y"] / 100))
    u.setdefault("first_s", (e["timestamp"] - f["startTime"]) / 1000)
for e in deaths:
    k = (e.get("targetID"), e.get("targetInstance", 0))
    if k in units: units[k]["death_s"] = (e["timestamp"] - f["startTime"]) / 1000
for u in sorted(units.values(), key=lambda u: u["first_s"]):
    print(json.dumps(u))
print(w.points_line() if hasattr(w, "points_line") else "", file=sys.stderr)
