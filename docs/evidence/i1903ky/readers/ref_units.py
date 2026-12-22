#!/usr/bin/env python3
"""ref_units.py OUTDIR: every enemy unit of nMqTCFLx9XH31vG6#14 with its entry, the first hit it took and the first it dealt, its death and its
positions, and the players' positions per second. units.json {units:[{key,entry,name,owner,took,dealt,first,death,pos:[[t,x,y]]}]}, players.json
{spec:[[t,x,y]]}. Positions are world coordinates: x = log y / 100, y = -log x / 100. Players are named by class only."""
import sys, json
from pathlib import Path
sys.dont_write_bytecode = True; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L
CODE, FID = "nMqTCFLx9XH31vG6", 14
class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.5
w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
f = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (CODE, FID))["fights"][0]
h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType petOwner } } } } }' % (CODE, FID))
A = {a["id"]: a for a in h["masterData"]["actors"]}; P = set(h["fights"][0]["friendlyPlayers"]); S0 = f["startTime"]
def paged(dt, host, res):
    out, start = [], S0
    while start:
        e = rep('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d%s, limit: 10000) { data nextPageTimestamp } } } }'
                % (CODE, dt, host, FID, start, f["endTime"], ", includeResources: true" if res else ""))["events"]
        out += e["data"]; start = e.get("nextPageTimestamp")
    return out
dd, dt, de = paged("DamageDone", "Friendlies", True), paged("DamageTaken", "Friendlies", True), paged("Deaths", "Enemies", False)
U, PL = {}, {}
def xy(e): return round(e["y"] / 100, 1), round(-e["x"] / 100, 1)
def unit(i, n):
    a = A.get(i)
    if not a or a["type"] != "NPC": return None
    return U.setdefault((i, n or 0), dict(key=f"{i}.{n or 0}", entry=a["gameID"], name=a["name"], owner=a.get("petOwner"), took=None, dealt=None, death=None, pos=[]))
for e in sorted(dd + dt, key=lambda e: e["timestamp"]):
    t = round((e["timestamp"] - S0) / 1000, 2); src, tgt, ra = e.get("sourceID"), e.get("targetID"), e.get("resourceActor")
    if tgt in P:
        u = unit(src, e.get("sourceInstance"))
        if u and u["dealt"] is None: u["dealt"] = t
        if "x" in e:
            if ra == 1 and u: u["pos"].append([t, *xy(e)])
            if ra == 2: PL.setdefault(A[tgt]["subType"], []).append([t, *xy(e)])
    else:
        u = unit(tgt, e.get("targetInstance"))
        if u and u["took"] is None: u["took"] = t
        if "x" in e:
            if ra == 2 and u: u["pos"].append([t, *xy(e)])
            if ra == 1 and src in P: PL.setdefault(A[src]["subType"], []).append([t, *xy(e)])
for e in de:
    k = (e.get("targetID"), e.get("targetInstance") or 0)
    if k in U: U[k]["death"] = round((e["timestamp"] - S0) / 1000, 2)
out = Path(sys.argv[1]); rows = []
for u in U.values():
    u["first"] = min(x for x in (u["took"], u["dealt"]) if x is not None); u["pos"].sort(); rows.append(u)
rows.sort(key=lambda u: u["first"])
json.dump(rows, open(out / "units.json", "w")); json.dump({k: sorted(v) for k, v in PL.items()}, open(out / "players.json", "w"))
print(len(rows), "units", {k: len(v) for k, v in PL.items()}, "fight", (f["endTime"] - S0) / 1000)
