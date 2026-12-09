import sys, json, statistics, random
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
from pathlib import Path
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
import time
_q = w.query
def q(x):
    for i in range(12):
        try: return _q(x)
        except wcllib.WclError as e:
            if "429" not in str(e): raise
            time.sleep(30)
    return _q(x)
w.query = q
EID, WDIFF, N = 3492, 1, int(sys.argv[1]) if len(sys.argv) > 1 else 20
codes = set()
for page in range(1, 6):
    cr = w.query("{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps, page: %d) } } }" % (EID, WDIFF, page))["worldData"]["encounter"]["characterRankings"]
    codes.update(x["report"]["code"] for x in cr.get("rankings", []))
    if not cr.get("hasMorePages"): break
keys = sorted(codes); random.Random(1).shuffle(keys)
fights, seen = [], set()
for code in keys:
    if len(fights) >= N: break
    rep = w.query('{ reportData { report(code: "%s") { code title startTime endTime zone { id } fights { id encounterID name difficulty kill startTime endTime size fightPercentage bossPercentage gameZone { id } } } } }' % code)["reportData"]["report"]
    for f in rep["fights"]:
        if f["encounterID"] == EID and f["kill"] and f["difficulty"] == WDIFF:
            k = round((rep["startTime"] + f["startTime"]) / 10000)
            if k not in seen:
                seen.add(k); fights.append((code, f["id"], (f["endTime"] - f["startTime"]) / 1000))
fights = fights[:N]
SP = {1287265: "Spectral Coils", 1286835: "Necrotic Vapors", 1: "Melee", 1307367: "Rage of the Shackled", 1299206: "Rattler Slam"}
shares = {k: [] for k in SP}; durs = []; tankshare = []; deaths = {}; coilhits=[]
for code, fid, dur in fights:
    t = w.query('{ reportData { report(code: "%s") { table(dataType: DamageTaken, fightIDs: [%d], viewBy: Ability) } } }' % (code, fid))["reportData"]["report"]["table"]["data"]
    ents = t["entries"]; total = sum(e["total"] for e in ents)
    if not total: continue
    durs.append(dur)
    by = {e["guid"]: e for e in ents}
    for k in SP: shares[k].append(100 * by.get(k, {}).get("total", 0) / total)
    d = w.query('{ reportData { report(code: "%s") { table(dataType: Deaths, fightIDs: [%d]) } } }' % (code, fid))["reportData"]["report"]["table"]["data"]
    for e in d.get("entries", []):
        a = (e.get("killingBlow") or {}).get("name", "?"); deaths[a] = deaths.get(a, 0) + 1
    print(f"{code}:{fid} {dur:6.1f}s coil {shares[1287265][-1]:5.1f}% vapors {shares[1286835][-1]:5.1f}% melee {shares[1][-1]:5.1f}% top: " + ", ".join(f"{e['name']}({e['guid']}) {100*e['total']/total:.1f}%" for e in sorted(ents, key=lambda e: -e['total'])[:5]))
print(f"\n{len(durs)} raid finder kills; duration median {statistics.median(durs):.1f}s min {min(durs):.1f} max {max(durs):.1f}")
for k, n in SP.items():
    v = shares[k]; print(f"{n:22s} {k:8d} share median {statistics.median(v):5.1f}%  min {min(v):5.1f}  max {max(v):5.1f}")
print("deaths by killing blow over the sample:", sorted(deaths.items(), key=lambda x: -x[1])[:10])
