import json, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
code, fid = "Rq8vjW6TXLaMwYPA", 1
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40)
C = json.loads(Path("/tmp/i1903ac-scripts/casts.json").read_text())
st, actors = C["st"], {int(k): v for k, v in C["actors"].items()}
en = max(e["timestamp"] for e in C["events"])
def buffs(aid):
    out, start = [], st
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: Buffs, fightIDs: [%d], startTime: %s, endTime: %s, abilityID: %d, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, start, en, aid))
        e = w.query(q)["reportData"]["report"]["events"]; out += e["data"]; start = e.get("nextPageTimestamp")
    return out
for aid in (int(a) for a in sys.argv[1:]):
    ev = buffs(aid)
    print("ability", aid, len(ev), "events; types", sorted({e["type"] for e in ev}))
    casts = {}
    for e in C["events"]:
        if e.get("type") == "cast" and "versatility" in e: casts.setdefault(e["sourceID"], []).append((e["timestamp"], e["versatility"]))
    steps = {}
    for e in ev:
        if e["type"] not in ("applybuff", "removebuff", "applybuffstack", "removebuffstack", "refreshbuff"): continue
        tid = e["targetID"]; cs = casts.get(tid, [])
        before = [v for t, v in cs if e["timestamp"] - 3000 < t < e["timestamp"]]
        after = [v for t, v in cs if e["timestamp"] < t < e["timestamp"] + 3000]
        if before and after:
            steps.setdefault((actors.get(tid), e["type"]), []).append(after[0] - before[-1])
    for k, v in steps.items():
        v = sorted(v); print("  ", k, len(v), "median step", v[len(v)//2], "p25", v[len(v)//4], "p75", v[3*len(v)//4])
