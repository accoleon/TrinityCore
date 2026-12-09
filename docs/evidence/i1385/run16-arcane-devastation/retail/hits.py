"""Per-player hit counts, totals and uses of chosen abilities in the spec_mix.py sample (cache only).
usage: hits.py Class Spec id[,id...]"""
import sys, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, WD = 3492, 1
cls, spec, ids = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(",")]
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, WD, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"])
base = '{ reportData { report(code: "%s") { %s } } }'
for r in rows[:12]:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    dur = (f["endTime"] - f["startTime"]) / 1000
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]["actors"]
    sid = [a["id"] for a in pl if a["name"] == name]
    if not sid: continue
    t = lambda dt: w.query(base % (code, 'table(fightIDs: [%d], dataType: %s, sourceID: %d )' % (fid, dt, sid[0])))["reportData"]["report"]["table"]["data"]
    d = {e["guid"]: e for e in t("DamageDone")["entries"]}
    c = {e["guid"]: e for e in t("Casts")["entries"]}
    out = []
    for i in ids:
        e = d.get(i, {}); ce = c.get(i, {})
        out.append(f"{i}: casts {ce.get('total',0)} hits {e.get('hitCount',0)} dmg {e.get('total',0)/1e6:.2f}M uses {e.get('uses','')}")
    print(f"{name:14s} {dur:5.0f}s  " + " | ".join(out))
