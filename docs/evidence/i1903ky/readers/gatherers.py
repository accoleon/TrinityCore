#!/usr/bin/env python3
"""gatherers.py X0 X1 Y0 Y1 T0 T1 [ENTRY]: per +24 log, where each creature of the box stood at the first hit it took between T0 and T1 s."""
import sys
from pathlib import Path
sys.dont_write_bytecode = True; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.5
w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
x0, x1, y0, y1, t0, t1 = map(float, sys.argv[1:7]); only = int(sys.argv[7]) if len(sys.argv) > 7 else 0
for code, fid in [("Rq8vjW6TXLaMwYPA", 1), ("36Q9x2WAbDnG4rBv", 28), ("1gtpwxF3DGCTaXhP", 10), ("87RHznXKB94bpfDg", 57), ("CX2H3BzaRfc6gykG", 6), ("GLnc8tjfHygRvNd4", 13), ("nMqTCFLx9XH31vG6", 14)]:
    h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType petOwner } } } } }' % (code, fid))
    s0 = h["fights"][0]["startTime"]; A = {a["id"]: a for a in h["masterData"]["actors"]}; st = int(s0 + t0 * 1000); seen = {}
    while st:
        e = rep('{ reportData { report(code: "%s") { events(dataType: DamageDone, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, st, int(s0 + t1 * 1000)))["events"]
        for d in e["data"]:
            a = A.get(d.get("targetID"), {})
            if a.get("type") == "NPC" and d.get("resourceActor") == 2 and "x" in d:
                seen.setdefault((d["targetID"], d.get("targetInstance", 0)), ((d["timestamp"] - s0) / 1000, d["y"] / 100, -d["x"] / 100, a["gameID"], a["name"]))
        st = e.get("nextPageTimestamp")
    print(code, fid)
    for k, (t, x, y, g, n) in sorted(seen.items(), key=lambda i: i[1]):
        if x0 <= x <= x1 and y0 <= y <= y1 and (not only or g == only): print(f"   {t:6.1f} {n:22s} ({x:.1f},{y:.1f}) {k[1]}")
