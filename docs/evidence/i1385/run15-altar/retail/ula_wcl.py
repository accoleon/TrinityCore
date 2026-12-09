import sys, json, random, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, WD = 3492, 1
def rq(p): return "{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps, page: %d) } } }" % (EID, WD, p)
def fq(c): return ('{ reportData { report(code: "%s") { code title startTime endTime zone { id } fights { id encounterID name '
            'difficulty kill startTime endTime size fightPercentage bossPercentage gameZone { id } } } } }' % c)
codes=set()
for p in range(1,6):
    cr=w.query(rq(p))["worldData"]["encounter"]["characterRankings"]
    codes.update(x["report"]["code"] for x in cr.get("rankings",[]))
    if not cr.get("hasMorePages"): break
keys=sorted(codes); random.Random(1).shuffle(keys)
out,seen=[],set()
for c in keys:
    if len(out)>=30: break
    rep=w.query(fq(c))["reportData"]["report"]
    for f in rep["fights"]:
        if f["encounterID"]==EID and f["kill"] and f["difficulty"]==WD:
            k=round((rep["startTime"]+f["startTime"])/10000)
            if k not in seen: seen.add(k); out.append((c,f["id"],f["startTime"],f["endTime"],f["size"]))
out=out[:30]
json.dump(out, open("./fights_ula.json","w"))
print(len(out), "fights; live", w.live)
