"""Retail Arcane: one ranked player's event trace (casts, Clearcasting, Arcane Soul, Overpowered Missiles, Missiles waves)
over a window. usage: python3 -I wcl_cc_trace.py <encounter id> <rank index from the low end> <start s> <len s>"""
import sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, IDX, T0, LEN = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "Mage", specName: "Arcane", page: 1) } } }'
             % EID)["worldData"]["encounter"]["characterRankings"]["rankings"]
r = sorted(cr, key=lambda r: r["amount"])[IDX]
code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
base = '{ reportData { report(code: "%s") { %s } } }'
f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } abilities { gameID name } }'))["reportData"]["report"]["masterData"]
names = {a["gameID"]: a["name"] for a in pl["abilities"]}
sid = [a["id"] for a in pl["actors"] if a["name"] == name][0]
evs, s = [], f["startTime"]
while s:
    e = w.query(base % (code, 'events(fightIDs: [%d], sourceID: %d, startTime: %d, endTime: %d, dataType: All, limit: 10000) { data nextPageTimestamp }'
                        % (fid, sid, s, f["endTime"])))["reportData"]["report"]["events"]
    evs += e["data"]; s = e.get("nextPageTimestamp")
KEEP = {263725, 451038, 1277009, 1242974, 1223797, 1295942, 449569, 7268, 365362}
print(name)
for e in evs:
    t = (e["timestamp"] - f["startTime"]) / 1000
    if t < T0 or t > T0 + LEN or e.get("sourceID") != sid:
        continue
    ab = e.get("abilityGameID")
    if e["type"] in ("cast", "begincast") or ab in KEEP:
        if e["type"] == "damage" and ab == 7268 and e.get("targetID") != e.get("targetID"):
            continue
        print(f"{t:8.3f} {e['type']:16s} {ab} {names.get(ab, ab)} stack={e.get('stack', '')} tgt={e.get('targetID')}")
