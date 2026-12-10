"""The talent entries (TraitNodeEntry id, rank) of the ten Warcraft Logs raid finder players around the median of one spec on
Nek'zali (DungeonEncounter 3470), from their CombatantInfo at pull. usage: python3 -I wcl_talents.py 3470 <class> <spec> <out.json>"""
import sys, json
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, cls, spec = int(sys.argv[1]), sys.argv[2], sys.argv[3]
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "%s", specName: "%s", page: %d) } } }' % (EID, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"]); mid = len(rows)//2; sample = rows[mid-5:mid+5]
out = []
for r in sample:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } abilities { gameID name } }'))["reportData"]["report"]["masterData"]
    ids = [a["id"] for a in pl["actors"] if a["name"] == name]
    if not ids: continue
    ev = w.query(base % (code, 'events(fightIDs: [%d], dataType: CombatantInfo, startTime: %d, endTime: %d) { data }' % (fid, f["startTime"], f["endTime"])))["reportData"]["report"]["events"]["data"]
    ci = next((e for e in ev if e.get("sourceID") == ids[0]), None)
    if ci: out.append({"name": name, "talentTree": ci.get("talentTree"), "keys": list(ci.keys())})
json.dump(out, open(sys.argv[4], "w"))
print(len(out), out[0]["keys"] if out else None)
