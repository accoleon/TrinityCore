#!/usr/bin/env python3
"""Every reference player's game position (Rq8vjW6TXLaMwYPA#1) per second in a window, from its own casts and the damage
and heals it does with includeResources (resourceActor 1 = the source), and every enemy's first event (damage to or
from a player) with its position. Game coordinates: game_x = wcl_y/100, game_y = -wcl_x/100.
Usage: ref_party_pos.py A B   (fight seconds)"""
import os, sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
a, b = float(sys.argv[1]), float(sys.argv[2])
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType petOwner gameID } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
N = {x["id"]: x for x in md["actors"]}
A = {x["gameID"]: x["name"] for x in md["abilities"]}
def events(dt, host, extra=""):
    ev, start = [], int(T0 + a * 1000)
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
             % (CODE, dt, host, FID, start, int(T0 + b * 1000), extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    for x in ev: x["t_s"] = (x["timestamp"] - T0) / 1000
    return ev
PARTY = ("Monksea", "Murtaz", "Xhanon", "Farover", "Tomelvis")
players = {i: x for i, x in N.items() if x["type"] == "Player" and x["name"] in PARTY}
pos = defaultdict(dict)   # player -> second -> (x,y)
casts = defaultdict(list)
for dt in ("Casts", "DamageDone", "Healing"):
    for e in events(dt, "Friendlies", ", includeResources: true"):
        s = e.get("sourceID")
        if s in players and "x" in e and e.get("resourceActor", 1) == 1:
            pos[s].setdefault(int(e["t_s"]), (e["y"] / 100, -e["x"] / 100))
        if dt == "Casts" and s in players and e.get("type") == "cast":
            casts[s].append((e["t_s"], A.get(e.get("abilityGameID"), e.get("abilityGameID")), N.get(e.get("targetID"), {}).get("name", "")))
for dt in ("DamageTaken",):
    for e in events(dt, "Friendlies", ", includeResources: true"):
        t = e.get("targetID")
        if t in players and "x" in e and e.get("resourceActor") == 2:
            pos[t].setdefault(int(e["t_s"]), (e["y"] / 100, -e["x"] / 100))
names = {i: f'{players[i]["name"]}({players[i]["subType"]})' for i in players}
print("second | " + " | ".join(names[i] for i in sorted(players)))
for sec in range(int(a), int(b) + 1):
    row = []
    for i in sorted(players):
        p = pos[i].get(sec)
        row.append(f"({p[0]:.0f},{p[1]:.0f})" if p else "-")
    print(f"{sec:4d} | " + " | ".join(row))
print("== casts (utility)")
for i in sorted(players):
    for t, ab, tg in casts[i]:
        print(f"{t:7.2f} {names[i]:24s} {ab} -> {tg}")
print("== enemy first event (damage taken from a player): position")
seen = {}
for e in events("DamageDone", "Friendlies", ", includeResources: true"):
    tg = e.get("targetID"); key = (tg, e.get("targetInstance"))
    if tg in N and N[tg]["type"] == "NPC" and key not in seen and "x" in e and e.get("resourceActor") == 2:
        seen[key] = (e["t_s"], N[tg]["name"], e["y"] / 100, -e["x"] / 100, names.get(e.get("sourceID"), N.get(e.get("sourceID"), {}).get("name")))
for k, (t, n, x, y, src) in sorted(seen.items(), key=lambda kv: kv[1][0]):
    print(f"{t:7.2f} {n}#{k[1]} at ({x:.1f},{y:.1f}) first hit by {src}")
