"""The +24 logs with a Holy Paladin: casts, damage taken, player buffs and deaths of the whole run. The queries are those of the shared cache. usage: ref_fetch.py OUT.json"""
import json, sys
from pathlib import Path
sys.dont_write_bytecode = True; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    error = RuntimeError; budget_error = RuntimeError
    def pace(self): return 1.2
w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
RUN = [("nMqTCFLx9XH31vG6", 14), ("Rq8vjW6TXLaMwYPA", 1), ("36Q9x2WAbDnG4rBv", 28), ("1gtpwxF3DGCTaXhP", 10), ("87RHznXKB94bpfDg", 57), ("CX2H3BzaRfc6gykG", 6), ("GLnc8tjfHygRvNd4", 13)]
def rep(q): return w.query(q)["reportData"]["report"]
def events(c, f, a, b, dt, host, res):
    out = []; s = a
    while s:
        e = rep('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d%s, limit: 10000) { data nextPageTimestamp } } } }' % (c, dt, host, f, s, b, ", includeResources: true" if res else ""))["events"]
        out += e["data"]; s = e.get("nextPageTimestamp")
    return out
out = []
for c, f in RUN:
    d = rep('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) } } }' % (c, f))["playerDetails"]["data"]["playerDetails"]
    specs = {p["id"]: p["type"] + "-" + (p["specs"][0]["spec"] if p.get("specs") else "?") for r in d.values() for p in r}
    print(c, f, sorted(specs.values()), flush=True)
    if "Paladin-Holy" not in specs.values(): continue
    h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers name keystoneLevel dungeonPulls { startTime endTime name } } masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }' % (c, f))
    F = h["fights"][0]; a, b = F["startTime"], F["endTime"]
    r = dict(code=c, F=F, P=specs, npc={x["id"]: x["name"] for x in h["masterData"]["actors"] if x["type"] == "NPC"}, N={x["gameID"]: x["name"] for x in h["masterData"]["abilities"]})
    for k, dt, res in (("c", "Casts", 1), ("dt", "DamageTaken", 1), ("b", "Buffs", 0), ("de", "Deaths", 0)): r[k] = events(c, f, a, b, dt, "Friendlies", res)
    out.append(r); print(c, F["keystoneLevel"], {k: len(r[k]) for k in ("c", "dt", "b", "de")}, w.points_line(), flush=True)
json.dump(out, open(sys.argv[1], "w"))
