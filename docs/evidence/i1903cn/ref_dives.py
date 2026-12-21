#!/usr/bin/env python3
"""Razor Dive per Keen-Eyed Striker in the reference (Warcraft Logs Rq8vjW6TXLaMwYPA#1, whole fight): each Striker unit's
(sourceID + sourceInstance) dive casts (1238440 cast events, and the 1238439 debuff applications/stacks when the cast
carries no target), the victim of each, and how often a Striker's next dive goes to the same victim as its last.
Usage: ref_dives.py [FROM_S] [TO_S]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
FROM = float(sys.argv[1]) if len(sys.argv) > 1 else 0.0
TO = float(sys.argv[2]) if len(sys.argv) > 2 else 2000.0
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID petOwner } } fights(fightIDs: [1]) { startTime endTime } } } }' % CODE)["reportData"]["report"]
names = {a["id"]: (a["subType"] or a["name"]) for a in md["masterData"]["actors"]}
end = md["fights"][0]["endTime"]
A, B = T0 + int(FROM * 1000), min(end, T0 + int(TO * 1000))


def fetch(dt, extra):
    ev, start = [], A
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, hostilityType: Enemies %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, B, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


casts = [x for x in fetch("Casts", ", abilityID: 1238440") if x.get("type") == "cast"]
auras = [x for x in fetch("Debuffs", ", abilityID: 1238439") if x.get("type") in ("applydebuff", "applydebuffstack", "refreshdebuff")]
print(f"== Razor Dive casts {len(casts)}, debuff applications {len(auras)}")
per = collections.defaultdict(list)
for x in casts:
    tg = x.get("targetID")
    if tg is None:
        # the cast's victim: the debuff application from the same source within 1.5 s
        m = next((a for a in auras if a.get("sourceID") == x.get("sourceID") and a.get("sourceInstance") == x.get("sourceInstance") and 0 <= a["timestamp"] - x["timestamp"] <= 1500), None)
        tg = m.get("targetID") if m else None
    per[(x.get("sourceID"), x.get("sourceInstance", 0))].append(((x["timestamp"] - T0) / 1000, names.get(tg, tg)))
same = diff = 0
victims = collections.Counter()
for k, seq in sorted(per.items(), key=lambda kv: kv[1][0][0]):
    print(f"  Striker {k[0]}.{k[1]}: " + ", ".join(f"{t:.1f}>{v}" for t, v in seq))
    for (_, a), (_, b) in zip(seq, seq[1:]):
        same += a == b; diff += a != b
    victims.update(v for _, v in seq)
print(f"  consecutive dives of one Striker on the same victim: {same}, on another: {diff}")
print(f"  victims: " + ", ".join(f"{v} {n}" for v, n in victims.most_common()))
