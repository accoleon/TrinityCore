import sys, math
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, log=lambda m: print(m, file=sys.stderr))
code, fid, abil = sys.argv[1], int(sys.argv[2]), sys.argv[3]
fights = w.query('{ reportData { report(code: "%s") { fights { id encounterID difficulty kill startTime endTime } } } }' % code)["reportData"]["report"]["fights"]
f = [x for x in fights if x["id"] == fid][0]
q = ('{ reportData { report(code: "%s") { events(dataType: All, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d, '
     'filterExpression: "ability.id in (%s)", includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (code, fid, f["startTime"], f["endTime"], abil))
e = w.query(q)["reportData"]["report"]["events"]["data"]
WX, WY = 205.8, -0.18
for ev in e:
    xy = ""
    if "x" in ev:
        X, Y = ev["y"]/100, -ev["x"]/100
        xy = f"world ({X:.1f}, {Y:.1f}) d={math.hypot(X-WX, Y-WY):.1f} facing={ev.get('facing')}"
    print(f"t={(ev['timestamp']-f['startTime'])/1000:7.2f} {ev['type']:<12} src={ev.get('sourceID')}/{ev.get('sourceInstance')} tgt={ev.get('targetID')}/{ev.get('targetInstance')} abil={ev.get('abilityGameID')} {xy}")
