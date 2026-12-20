import json, sys
from pathlib import Path
from collections import Counter
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
code, fid = "Rq8vjW6TXLaMwYPA", 1
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40)
f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors(type: "Player") { id name subType } } } } }' % (code, fid))["reportData"]["report"]
st, en = f["fights"][0]["startTime"], f["fights"][0]["endTime"]
actors = {a["id"]: a["subType"] for a in f["masterData"]["actors"]}
out, start = [], st
while start:
    q = ('{ reportData { report(code: "%s") { events(dataType: Casts, fightIDs: [%d], startTime: %s, endTime: %s, limit: 10000, includeResources: true) { data nextPageTimestamp } } } }' % (code, fid, start, en))
    e = w.query(q)["reportData"]["report"]["events"]; out += e["data"]; start = e.get("nextPageTimestamp")
Path("/tmp/i1903ac-scripts/casts.json").write_text(json.dumps(dict(st=st, actors=actors, events=out)))
by = {}
for e in out:
    if e.get("type") != "cast" or "versatility" not in e or e.get("sourceID") not in actors: continue
    by.setdefault(actors[e["sourceID"]], []).append(((e["timestamp"]-st)/1000, e["versatility"], e.get("attackPower"), e.get("itemLevel")))
for cls, rows in by.items():
    vs = sorted(r[1] for r in rows)
    print(cls, len(rows), "min", vs[0], "p10", vs[len(vs)//10], "med", vs[len(vs)//2], "p90", vs[9*len(vs)//10], "max", vs[-1])
    c = Counter(r[1]//100 for r in rows); print("   hist(%):", sorted(c.items()))
    print("   first casts:", [(round(t), v) for t, v, _, _ in rows[:8]])
