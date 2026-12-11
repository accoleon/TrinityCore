import sys, collections, statistics
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
from wcl import Wcl
w = Wcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
code = sys.argv[1]; fights = [int(x) for x in sys.argv[2].split(",")]; ab = int(sys.argv[3])
meta = w.query("""{ reportData { report(code: "%s") { fights { id startTime endTime }
  masterData { actors { id gameID name type petOwner } abilities { gameID name } } } } }""" % code)["reportData"]["report"]
fspan = {f["id"]: (f["startTime"], f["endTime"]) for f in meta["fights"]}
def events(dt, host, fid):
    s, e = fspan[fid]; out = []
    while s is not None:
        q = """{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }""" % (code, dt, host, fid, s, e)
        r = w.query(q)["reportData"]["report"]["events"]; out += r["data"]; s = r["nextPageTimestamp"]
    return out
d = collections.defaultdict(list)
for fid in fights:
    for ev in events("DamageTaken", "Friendlies", fid):
        if ev.get("type") == "damage" and ev.get("abilityGameID") == ab:
            d["tick" if ev.get("tick") else "direct"].append(ev.get("amount",0)+ev.get("absorbed",0))
for k, v in d.items(): print(k, len(v), round(statistics.mean(v)), round(statistics.median(v)), sum(v))
