#!/usr/bin/env python3
"""Every event of the party in both boss windows of the stored runs +21 to +25, one JSON per run and boss (tools/lib/wcl.py's response cache; run
from the root repo). fetch.py OUT_DIR"""
import glob, json, sys
sys.path.insert(0, "tools/lib")
import wcl
EV = "/home/accoleon/wowmidnight-runtime/evidence"
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=300)
KINDS = [("DamageDone", "Friendlies"), ("DamageTaken", "Friendlies"), ("Healing", "Friendlies"), ("Casts", "Friendlies"), ("Casts", "Enemies"), ("Buffs", "Friendlies"),
         ("Debuffs", "Friendlies"), ("Deaths", "Friendlies"), ("Interrupts", "Friendlies"), ("Dispels", "Friendlies"), ("Buffs", "Enemies")]
for level in range(21, 26):
    s = json.load(open(f"{EV}/i1903dv/pos/pos_{level}.json"))
    n = json.load(open(glob.glob(f"{EV}/i1903ey/nal/ref/{level}-*.json")[0]))
    pull = min(e["timestamp"] for e in n["boss"] if e.get("abilityGameID") == 1242860 and e["type"] == "begincast") - 5000
    end = max(e["timestamp"] for e in n["taken"])
    for boss, t0, t1 in (("sent", s["t0_ms"], int(s["t0_ms"] + s["len_s"] * 1000)), ("nal", pull, end)):
        out = {"level": level, "code": n["code"], "fight": n["fight"], "t0": t0, "t1": t1, "actors": s["actors"], "ev": {}}
        for dt, host in KINDS:
            at, rows = t0 - 10000, []
            while at:
                q = '{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (n["code"], dt, host, n["fight"], at, t1 + 4000)
                r = W.query(q)["reportData"]["report"]["events"]; rows += r["data"]; at = r["nextPageTimestamp"]
            out["ev"][dt + host[0]] = rows
        json.dump(out, open(f"{sys.argv[1]}/{boss}_{level}.json", "w"))
        print(boss, level, {k: len(v) for k, v in out["ev"].items()}, W.points_line(), flush=True)
