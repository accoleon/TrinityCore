"""The seven logged +24 runs: every event with resources (positions, health) from 8 s before each Fury of the War God to 6 s after its last Echoing Fury. usage: ref_fetch.py OUT.json"""
import json, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.5
w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: None)
RUN = [("Rq8vjW6TXLaMwYPA", 1), ("36Q9x2WAbDnG4rBv", 28), ("1gtpwxF3DGCTaXhP", 10), ("87RHznXKB94bpfDg", 57), ("CX2H3BzaRfc6gykG", 6), ("GLnc8tjfHygRvNd4", 13), ("nMqTCFLx9XH31vG6", 14)]
def rep(q): return w.query(q)["reportData"]["report"]
def events(code, fid, a, b, dt, host="Friendlies", ability=""):
    out = []
    while a:
        e = rep('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, hostilityType: %s, %slimit: 10000, includeResources: true) { data nextPageTimestamp } } } }' % (code, dt, fid, a, b, host, ability))["events"]
        out += e["data"]; a = e.get("nextPageTimestamp")
    return out
res = []
for code, fid in RUN:
    h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType petOwner } } } } }' % (code, fid))
    f = h["fights"][0]; P = set(f["friendlyPlayers"])
    A = {a["id"]: (a["subType"] if a["id"] in P else a["name"], a["gameID"], a["type"], a.get("petOwner")) for a in h["masterData"]["actors"]}
    hits = sorted((e for e in events(code, fid, f["startTime"], f["endTime"], "DamageTaken", ability="abilityID: 1243408, ") if e["type"] == "damage" and e["targetID"] in P), key=lambda e: e["timestamp"])
    G = []
    for e in hits:
        if G and e["timestamp"] - G[-1][-1]["timestamp"] < 12000: G[-1].append(e)
        else: G.append([e])
    for g in G:
        a, b = g[0]["timestamp"] - 12000, g[-1]["timestamp"] + 6000
        ev = []
        for dt, host in (("DamageTaken", "Friendlies"), ("DamageDone", "Friendlies"), ("Healing", "Friendlies"), ("Casts", "Friendlies"), ("Buffs", "Friendlies"), ("Casts", "Enemies")):
            for e in events(code, fid, a, b, dt, host): e["dt"] = dt + ("" if host == "Friendlies" else "E"); ev.append(e)
        res.append(dict(code=code, P={p: A[p][0] for p in P}, A=A, hits=g, ev=ev, start=f["startTime"])); print(code, len(g), len(ev), flush=True)
json.dump(res, open(sys.argv[1], "w"))
