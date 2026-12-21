#!/usr/bin/env python3
"""The reference Restoration Shaman's (Warcraft Logs Rq8vjW6TXLaMwYPA#1) heal picks over a window (default route pulls
1-10, fight 0-600 s): per Healing Wave 77472, Chain Heal 1064, Riptide 61295 and Unleash Life 73685 cast, the primary
target (self or the target's spec), the target's health before the heal (the heal event's hitPoints less its effective
amount) and the shaman's own health at the cast; then the self share per own-health band and per spell.
Usage: ref_heal_picks.py [FROM_S] [TO_S]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
FROM = float(sys.argv[1]) if len(sys.argv) > 1 else 0.0
TO = float(sys.argv[2]) if len(sys.argv) > 2 else 600.0
A, B = T0 + int(FROM * 1000), T0 + int(TO * 1000)
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType } } playerDetails(fightIDs: [1]) } } }' % CODE)["reportData"]["report"]
sham = next(a["id"] for a in md["masterData"]["actors"] if a["subType"] == "Shaman" and a["type"] == "Player")
spec = {}
for r, lst in md["playerDetails"]["data"]["playerDetails"].items():
    for p in lst:
        spec[p["id"]] = p.get("type")


def fetch(dt, extra=""):
    ev, start = [], A
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, B, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


NAMES = {77472: "Healing Wave", 1064: "Chain Heal", 61295: "Riptide", 73685: "Unleash Life"}
casts = [x for x in fetch("Casts", ", sourceID: %d" % sham) if x.get("type") == "cast" and x.get("abilityGameID") in NAMES]
heals = [x for x in fetch("Healing", ", sourceID: %d" % sham) if x.get("type") == "heal" and x.get("abilityGameID") in NAMES and not x.get("tick")]
rows = []
for c in casts:
    sp, tg = c["abilityGameID"], c.get("targetID")
    h = next((x for x in heals if x["abilityGameID"] == sp and x.get("targetID") == tg and 0 <= x["timestamp"] - c["timestamp"] <= 1500), None)
    thp = None
    if h and h.get("maxHitPoints"):
        thp = 100 * (h["hitPoints"] - h.get("amount", 0)) / h["maxHitPoints"]
    own = 100 * c["hitPoints"] / c["maxHitPoints"] if c.get("maxHitPoints") else None
    rows.append((sp, "self" if tg == sham else spec.get(tg, "?"), thp, own))
print(f"== reference shaman heal picks {FROM:.0f}-{TO:.0f} s: {len(rows)} casts")
for sp in NAMES:
    r = [x for x in rows if x[0] == sp]
    if not r:
        continue
    by = collections.Counter(x[1] for x in r)
    th = sorted(x[2] for x in r if x[2] is not None)
    print(f"  {NAMES[sp]}: {len(r)} casts; targets " + ", ".join(f"{k} {v}" for k, v in by.most_common()) + (f"; target health before median {th[len(th)//2]:.0f}%" if th else ""))
    for x in r:
        pass
print("  by own health at the cast: casts, on itself (Healing Wave / Chain Heal / Riptide / Unleash Life)")
for lo, hi in ((0, 50), (50, 70), (70, 85), (85, 101)):
    r = [x for x in rows if x[3] is not None and lo <= x[3] < hi]
    parts = []
    for sp in NAMES:
        rs = [x for x in r if x[0] == sp]
        parts.append(f"{NAMES[sp]} {sum(1 for x in rs if x[1] == 'self')}/{len(rs)}")
    print(f"    own {lo}-{hi}%: {len(r)} casts; self " + ", ".join(parts))
print("  Healing Wave on another member: target, its health before, own health")
for x in rows:
    if x[0] == 77472 and x[1] != "self":
        print(f"    {x[1]} {x[2] if x[2] is None else round(x[2])}% own {x[3] if x[3] is None else round(x[3])}%")
print("  Healing Wave on itself: own health")
print("    " + ", ".join(f"{round(x[3]) if x[3] is not None else '?'}%" for x in rows if x[0] == 77472 and x[1] == "self"))
