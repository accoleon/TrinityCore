#!/usr/bin/env python3
"""The reference tank's (Rq8vjW6TXLaMwYPA#1, actor 1) gather into route pull 10/11 from Warcraft Logs (cached through
tools/lib/wcl.py): every cast of the tank with its own game position (includeResources), the tank's buffs gained,
every enemy's first event in the window (damage to or from a player, position), and the melee swings on the tank.
Game coordinates: game_x = wcl_y/100, game_y = -wcl_x/100. Usage: ref_gather.py [A B]  (window s, default 100 126)"""
import os, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0, TANK = "Rq8vjW6TXLaMwYPA", 1, 7389, 1
a, b = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (100.0, 126.0)
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType petOwner gameID } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
N = {x["id"]: x["name"] for x in md["actors"]}
A = {x["gameID"]: x["name"] for x in md["abilities"]}
def events(dt, host, extra=""):
    ev, start = [], int(T0 + a * 1000)
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
             % (CODE, dt, host, FID, start, int(T0 + b * 1000), extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    for x in ev: x["t_s"] = (x["timestamp"] - T0) / 1000
    return ev
def gp(e):
    return (e["y"] / 100, -e["x"] / 100) if "x" in e else None
print(f"== tank casts {a:.0f}-{b:.0f} s (tank game position at the cast)")
casts = events("Casts", "Friendlies", ", includeResources: true, sourceID: %d" % TANK)
for e in casts:
    if e.get("type") not in ("cast", "begincast"): continue
    p = gp(e) if e.get("resourceActor", 1) == 1 else None
    print(f"{e['t_s']:7.2f} {e['type']:9s} {A.get(e.get('abilityGameID'), e.get('abilityGameID'))} ({e.get('abilityGameID')}) -> {N.get(e.get('targetID'), e.get('targetID'))}#{e.get('targetInstance', 0)}"
          + (f"  tank ({p[0]:.1f},{p[1]:.1f})" if p else ""))
print("== tank buffs applied")
for e in events("Buffs", "Friendlies", ", targetID: %d" % TANK):
    if e.get("type") in ("applybuff", "removebuff"):
        print(f"{e['t_s']:7.2f} {e['type']:10s} {A.get(e.get('abilityGameID'), e.get('abilityGameID'))} ({e.get('abilityGameID')}) from {N.get(e.get('sourceID'))}")
print("== enemies: first event in the window (position of the enemy when the event carries it)")
first = {}
for e in events("DamageTaken", "Enemies", ", includeResources: true") + events("DamageDone", "Enemies", ", includeResources: true"):
    k = (e.get("targetID"), e.get("targetInstance", 0)) if e.get("type") == "damage" and N.get(e.get("targetID")) and e.get("resourceActor") == 2 else None
for dt in ("DamageTaken", "DamageDone", "Casts"):
    for e in events(dt, "Enemies", ", includeResources: true"):
        # enemy side: DamageDone = enemy deals, DamageTaken = enemy takes
        if dt == "DamageTaken": k = (e.get("targetID"), e.get("targetInstance", 0)); ra = 2
        else: k = (e.get("sourceID"), e.get("sourceInstance", 0)); ra = 1
        p = gp(e) if e.get("resourceActor") == ra else None
        cur = first.get(k)
        if cur is None or e["t_s"] < cur[0] or (cur[2] is None and p):
            if cur is None or e["t_s"] < cur[0]:
                first[k] = (e["t_s"], f"{dt}:{A.get(e.get('abilityGameID'), e.get('abilityGameID'))} {N.get(e.get('sourceID'))}->{N.get(e.get('targetID'))}", p or (cur[2] if cur else None))
            else:
                first[k] = (cur[0], cur[1], p)
for k, (t, d, p) in sorted(first.items(), key=lambda kv: kv[1][0]):
    print(f"{t:7.2f} {N.get(k[0], k[0])}#{k[1]:<3d} {d}" + (f"  pos ({p[0]:.1f},{p[1]:.1f})" if p else ""))
print("== melee swings on the tank")
for e in events("DamageTaken", "Friendlies", ", sourceID: %d" % TANK):
    if e.get("abilityGameID") == 1 and e.get("targetID", TANK) == TANK and e.get("type") == "damage":
        print(f"{e['t_s']:7.2f} {N.get(e.get('sourceID'))}#{e.get('sourceInstance',0)} hitType {e.get('hitType')}")
print("== party casts (all players) with their target")
for e in events("Casts", "Friendlies"):
    if e.get("type") != "cast" or e.get("sourceID") == TANK: continue
    print(f"{e['t_s']:7.2f} {N.get(e.get('sourceID'))}: {A.get(e.get('abilityGameID'), e.get('abilityGameID'))} ({e.get('abilityGameID')}) -> {N.get(e.get('targetID'), e.get('targetID'))}")
