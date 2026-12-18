import sys, os
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as W
from pathlib import Path
c = W.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT","/home/accoleon/wowmidnight-runtime"))/"cache"/"warcraftlogs", reserve=40)
code, fight, gid = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
d = c.query('{ reportData { report(code:"%s") { masterData { actors { id name type subType petOwner gameID } } fights(fightIDs:[%d]) { id startTime endTime } } } }' % (code, fight))
r = d["reportData"]["report"]; f = r["fights"][0]
ids = {a["id"] for a in r["masterData"]["actors"] if a["gameID"] == gid}
names = {a["id"]: (a["name"] if a["type"] in ("NPC","Pet") else a["type"]+"-"+a["subType"]) for a in r["masterData"]["actors"]}
tot = {}
for ht in ("Friendlies", "Enemies"):
    t = f["startTime"]
    while t:
        q = '{ reportData { report(code:"%s") { events(fightIDs:[%d], startTime:%d, endTime:%d, hostilityType:%s, limit:10000) { data nextPageTimestamp } } } }' % (code, fight, t, f["endTime"], ht)
        e = c.query(q)["reportData"]["report"]["events"]
        for x in e["data"]:
            s, tg = x.get("sourceID"), x.get("targetID")
            if s in ids or tg in ids:
                k = (ht, x["type"], x.get("abilityGameID"), names.get(s), names.get(tg))
                tot[k] = tot.get(k, 0) + 1
        t = e.get("nextPageTimestamp")
print("illusion actor ids", ids, "fight length s", (f["endTime"]-f["startTime"])/1000)
for k, n in sorted(tot.items(), key=lambda x: -x[1]): print(n, k)
print(c.points_line())
