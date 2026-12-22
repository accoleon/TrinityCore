#!/usr/bin/env python3
"""fetch_tombs.py OUT.json: the seven +24 Den of Nalorakk logs of i1903-refs7: every event of Glacial Tomb 1241464 on a player, damage on the tomb creature 246591, its death,
Pulverize 1240280 begun, landed and its hits, through the project's Warcraft Logs client (tools/lib/wcl.py, cached, reserve 40)."""
import json, sys
from pathlib import Path
sys.dont_write_bytecode = True; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L


class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.5


w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda *a: print(*a, file=sys.stderr))
rep = lambda q: w.query(q)["reportData"]["report"]
out = []
for code in ("Rq8vjW6TXLaMwYPA", "36Q9x2WAbDnG4rBv", "1gtpwxF3DGCTaXhP", "87RHznXKB94bpfDg", "CX2H3BzaRfc6gykG", "GLnc8tjfHygRvNd4", "nMqTCFLx9XH31vG6"):
    r = rep('{ reportData { report(code: "%s") { fights { id name keystoneLevel keystoneTime startTime endTime friendlyPlayers } masterData { actors { id gameID type subType petOwner } } } } }' % code)
    fs = [f for f in r["fights"] if f.get("keystoneLevel") == 24 and "Nalorakk" in f["name"]]
    f = max(fs, key=lambda f: f["endTime"] - f["startTime"])
    P = {a["id"]: a["subType"] for a in r["masterData"]["actors"] if a["id"] in f["friendlyPlayers"]}
    own = {a["id"]: a["petOwner"] for a in r["masterData"]["actors"] if a.get("petOwner")}
    d = {"code": code, "fight": f["id"], "t0": f["startTime"], "players": P, "own": own, "ev": {}}
    for key, dt, side, flt in (("tomb", "Debuffs", "Friendlies", "ability.id=1241464"), ("dmg", "DamageDone", "Friendlies", "target.id=246591"), ("dead", "Deaths", "Enemies", "target.id=246591"),
                               ("cast", "Casts", "Enemies", "ability.id in (1240280,1241463)"), ("hit", "DamageTaken", "Friendlies", "ability.id=1240280"), ("own", "Casts", "Friendlies", "ability.id in (31224,58875,116841,1044,227847,446035,768,5487,642,24858,48707)")):
        rows, start = [], f["startTime"]
        while start:
            e = rep('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, filterExpression: "%s", limit: 10000) { data nextPageTimestamp } } } }'
                    % (code, dt, side, f["id"], start, f["endTime"], flt))["events"]
            rows += e["data"]; start = e.get("nextPageTimestamp")
        d["ev"][key] = rows
    print(code, f["id"], P, {k: len(v) for k, v in d["ev"].items()}, flush=True); out.append(d)
json.dump(out, open(sys.argv[1], "w"))
