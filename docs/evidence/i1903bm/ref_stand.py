#!/usr/bin/env python3
"""The reference tank's (Rq8vjW6TXLaMwYPA#1, Monk-Monksea) route pull 10 stand from Warcraft Logs (cached through
tools/lib/wcl.py): melee swings on the tank per second (all outcomes) and landed melee damage per second, the swing
spread (swings in the busiest second, seconds with 4+ swings), per source share of landed hits, avoided share, the
tank's health (includeResources) through the gather into the stand, the enemy deaths in order, and the tank's Spinning
Crane Kick channels with the swings that land inside them. Usage: ref_stand.py [A B]   (window in s, default 114 160)"""
import collections, os, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0, TANK = "Rq8vjW6TXLaMwYPA", 1, 7389, 1
a, b = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (114.0, 160.0)
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType petOwner gameID } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
N = {x["id"]: x["name"] for x in md["actors"]}
def events(dt, host, extra=""):
    ev, start = [], int(T0 + a * 1000)
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
             % (CODE, dt, host, FID, start, int(T0 + b * 1000), extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    for x in ev: x["t_s"] = (x["timestamp"] - T0) / 1000
    return ev
dt = [e for e in events("DamageTaken", "Friendlies", ", includeResources: true, sourceID: %d" % TANK) if e.get("targetID", TANK) == TANK]
melee = [e for e in dt if e.get("abilityGameID") == 1 and e.get("type") == "damage"]
AVOID = {7: "dodge", 8: "parry", 0: "miss"}
print(f"window {a:.0f}-{b:.0f} s; melee swings on the tank {len(melee)}, avoided {sum(1 for e in melee if e.get('hitType') in AVOID)} "
      f"({collections.Counter(AVOID.get(e.get('hitType'), 'landed') for e in melee)})")
per = collections.defaultdict(lambda: [0, 0, 0])
for e in melee:
    s = int(e["t_s"]); per[s][0] += 1
    if e.get("hitType") not in AVOID: per[s][1] += 1; per[s][2] += e.get("amount", 0) + e.get("absorbed", 0)
hp = {}
for e in dt:
    if e.get("hitPoints") is not None and e.get("maxHitPoints"): hp[int(e["t_s"])] = e["hitPoints"] * 100 // e["maxHitPoints"] if e["maxHitPoints"] > 100 else e["hitPoints"]
print("second  swings landed  landed-dmg(k)  tank-hp%")
for s in range(int(a), int(b) + 1):
    if s in per or s in hp: print(f"{s:6d} {per[s][0]:7d} {per[s][1]:6d} {per[s][2]/1e3:12.0f}  {hp.get(s, '')}")
sw = [v[0] for v in per.values()]
print(f"busiest second {max(sw) if sw else 0} swings; seconds with 4+ swings {sum(1 for x in sw if x >= 4)}; with 3+ landed {sum(1 for v in per.values() if v[1] >= 3)}; "
      f"max landed in one second {max((v[2] for v in per.values()), default=0)/1e6:.2f}M")
src = collections.Counter(); srca = collections.Counter()
for e in melee:
    srca[N.get(e.get("sourceID"), e.get("sourceID"))] += 1
    if e.get("hitType") not in AVOID: src[N.get(e.get("sourceID"), e.get("sourceID"))] += 1
tot = sum(src.values())
print("landed share by source: " + ", ".join(f"{k} {v}/{tot} {v*100/max(1,tot):.0f}% (of {srca[k]} swings)" for k, v in src.most_common()))
deaths = events("Deaths", "Enemies")
print("enemy deaths: " + ", ".join(f"{e['t_s']:.1f} {N.get(e.get('targetID'), e.get('targetID'))}" for e in deaths))
casts = events("Casts", "Friendlies", ", sourceID: %d" % TANK)
sck = [e["t_s"] for e in casts if e.get("abilityGameID") == 322729 and e.get("type") == "cast"]
dd = events("DamageDone", "Friendlies", ", sourceID: %d, abilityID: 107270" % TANK)
for t in sck:
    ticks = [e["t_s"] for e in dd if t - 0.05 <= e["t_s"] <= t + 3]
    end = max(ticks) if ticks else t + 1.5
    inn = [(round(e["t_s"], 2), AVOID.get(e.get("hitType"), "landed")) for e in melee if t <= e["t_s"] <= end]
    print(f"Spinning Crane Kick {t:.2f}-{end:.2f} s: swings inside {inn}")
