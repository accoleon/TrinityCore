#!/usr/bin/env python3
"""casts.py: when the group of nMqTCFLx9XH31vG6#14 cast its party-wide utility (haste, Shroud of Concealment, Tricks, grips, stops) and the uses that open the
first boss, in fight seconds; class names only."""
import sys, collections as C
from pathlib import Path
sys.dont_write_bytecode = True; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.5
w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
c, fid = "nMqTCFLx9XH31vG6", 14
h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }' % (c, fid))
f = h["fights"][0]; A = {a["id"]: a for a in h["masterData"]["actors"]}; N = {a["gameID"]: a["name"] for a in h["masterData"]["abilities"]}
st, by = f["startTime"], C.defaultdict(list)
while st:
    e = rep('{ reportData { report(code: "%s") { events(dataType: Casts, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (c, fid, st, f["endTime"]))["events"]
    for d in e["data"]:
        if d["type"] == "cast" and d["sourceID"] in f["friendlyPlayers"]: by[(A[d["sourceID"]]["subType"], d["abilityGameID"])].append(round((d["timestamp"] - f["startTime"]) / 1000))
    st = e.get("nextPageTimestamp")
for (cl, a), t in sorted(by.items()):
    if len(t) <= 40: print(cl, a, N.get(a), len(t), t)
