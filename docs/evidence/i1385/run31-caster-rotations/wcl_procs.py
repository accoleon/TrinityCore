"""Retail: one player's gains of a buff and the cast that came just before each gain, over the ranked players of a spec.
usage: python3 -I wcl_procs.py <encounter id> <class> <spec> <buff id> [n]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, cls, spec, BUFF = int(sys.argv[1]), sys.argv[2], sys.argv[3], int(sys.argv[4])
N = int(sys.argv[5]) if len(sys.argv) > 5 else 5
TYPES = tuple(sys.argv[6].split(",")) if len(sys.argv) > 6 else ("applybuff", "applybuffstack", "refreshbuff")
cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: dps, className: "%s", specName: "%s", page: 1) } } }'
             % (EID, cls, spec))["worldData"]["encounter"]["characterRankings"]["rankings"]
rows = sorted(cr, key=lambda r: r["amount"])[:N]
before = collections.Counter(); gains_pm = []; dts = collections.defaultdict(list); kinds = collections.Counter(); hits_between = collections.Counter()
for r in rows:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    f = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } abilities { gameID name } }'))["reportData"]["report"]["masterData"]
    names = {a["gameID"]: a["name"] for a in pl["abilities"]}
    ids = [a["id"] for a in pl["actors"] if a["name"] == name]
    if not ids:
        continue
    sid = ids[0]
    evs, s = [], f["startTime"]
    while s:
        e = w.query(base % (code, 'events(fightIDs: [%d], sourceID: %d, startTime: %d, endTime: %d, dataType: All, limit: 10000) { data nextPageTimestamp }'
                            % (fid, sid, s, f["endTime"])))["reportData"]["report"]["events"]
        evs += e["data"]; s = e.get("nextPageTimestamp")
    last, lastt, gains, lasthit = None, 0, 0, None
    for e in evs:
        if e["type"] == "cast" and e.get("sourceID") == sid:
            last, lastt = e.get("abilityGameID"), e["timestamp"]
        if e["type"] == "damage" and e.get("sourceID") == sid:
            lasthit = e.get("abilityGameID")
        if e.get("abilityGameID") == BUFF and e["type"] in TYPES and e.get("targetID") == sid:
            gains += 1; before[names.get(last, last)] += 1; kinds[e["type"]] += 1
            dts[names.get(last, last)].append(e["timestamp"] - lastt); hits_between[names.get(lasthit, lasthit)] += 1
    dur = (f["endTime"] - f["startTime"]) / 60000
    gains_pm.append(gains / dur)
    print(f"  {name}: {gains} gains of {BUFF} over {dur * 60:.0f} s = {gains / dur:.1f}/min")
print(f"gains/min per player: {[round(x, 1) for x in gains_pm]}")
print("cast just before each gain:")
for k, v in before.most_common(12):
    print(f"  {v:5d} {k}")
print("gain event types:", dict(kinds))
print("last damage event before each gain:", hits_between.most_common(6))
for k, v in dts.items():
    if len(v) > 5:
        v = sorted(v); print(f"  ms from the {k} cast to the gain: median {v[len(v)//2]}, p10 {v[len(v)//10]}, p90 {v[9*len(v)//10]}")
