import sys, math, collections
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=60, log=lambda m: print(m, file=sys.stderr))
wdiff = wcllib.DIFFICULTIES["raid-finder"]["wcl"][0]
N = int(sys.argv[1])
ranked = w.query("{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps) } } }" % (3470, wdiff))["worldData"]["encounter"]["characterRankings"]["rankings"]
kills = []
for r in ranked:
    k = (r["report"]["code"], r["report"]["fightID"])
    if k not in kills: kills.append(k)
kills = kills[:N]
WX, WY = 205.8, -0.18
pts = []
for code, fid in kills:
    fights = w.query('{ reportData { report(code: "%s") { fights { id encounterID difficulty kill startTime endTime } } } }' % code)["reportData"]["report"]["fights"]
    f = [x for x in fights if x["id"] == fid][0]
    q = ('{ reportData { report(code: "%s") { events(dataType: All, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d, '
         'filterExpression: "ability.id in (1287533,1290322)", includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, f["startTime"], f["endTime"]))
    e = w.query(q)["reportData"]["report"]["events"]["data"]
    rows = []
    for ev in e:
        if ev["type"] == "cast" and "x" in ev:
            X, Y = ev["y"]/100, -ev["x"]/100
            t = (ev['timestamp']-f['startTime'])/1000
            rows.append((t, X, Y, ev.get("facing")))
            pts.append((X, Y, ev.get("facing"), code, t))
    print(f"{code}#{fid} {(f['endTime']-f['startTime'])/1000:.0f}s: " + "; ".join(f"{t:.1f}:({X:.1f},{Y:.1f})" for t, X, Y, _ in rows))
# cluster within 2 yd
cl = []
for X, Y, fa, code, t in pts:
    for c in cl:
        if math.hypot(c["x"]-X, c["y"]-Y) < 2.0:
            c["p"].append((X, Y, fa)); break
    else:
        cl.append(dict(x=X, y=Y, p=[(X, Y, fa)]))
print("clusters:")
for c in sorted(cl, key=lambda c: math.atan2(c["y"]-WY, c["x"]-WX)):
    xs = [p[0] for p in c["p"]]; ys = [p[1] for p in c["p"]]; fs = [p[2] for p in c["p"] if p[2] is not None]
    mx, my = sum(xs)/len(xs), sum(ys)/len(ys)
    print(f"  ({mx:7.2f}, {my:7.2f}) n={len(xs):3d} d={math.hypot(mx-WX,my-WY):5.1f} spread={max(math.hypot(x-mx,y-my) for x,y in zip(xs,ys)):.2f} facing={sorted(set(fs))[:4]}")
