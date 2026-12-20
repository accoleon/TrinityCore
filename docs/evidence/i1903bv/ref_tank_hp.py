import os, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type } } } } }' % CODE)["reportData"]["report"]["masterData"]
tank = next(a["id"] for a in md["actors"] if a["name"] == "Monksea")
ev, start = [], T0 + 16000
while start:
    q = ('{ reportData { report(code: "%s") { events(dataType: DamageTaken, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true) { data nextPageTimestamp } } } }' % (CODE, FID, start, T0 + 46000))
    e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
stand = 31.0
mins = [101, 101, 101]; swings = 0; first = None
for x in ev:
    if x.get("targetID") != tank or x.get("type") != "damage":
        continue
    t = (x["timestamp"] - T0) / 1000
    hp = x.get("hitPoints"); mx = x.get("maxHitPoints")
    if t < stand and x.get("abilityGameID") == 1:
        swings += 1
    if hp is not None and t >= stand and t < stand + 15:
        k = int((t - stand) // 5); mins[k] = min(mins[k], hp if mx is None else 100 * hp / mx)
        if first is None: first = (t, hp)
print("swings before stand (melee ability 1):", swings, "min hp% per 5 s from stand 31.0:", mins, "first:", first)
