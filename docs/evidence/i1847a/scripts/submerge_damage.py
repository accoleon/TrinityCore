"""Twin Fangs (3421) raid finder: damage taken and deaths of the players from 160 to 188 s after the pull, per ability, per fight."""
import sys, json
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=60)
FIGHTS = json.load(open("/home/accoleon/wowmidnight/build/twin-fangs-timings/fights_cache.json"))
RES = json.load(open("/home/accoleon/wowmidnight/docs/evidence/i1712/wcl-submerge/results.json"))
LO, HI = 158000, 190000


def events(code, fid, start, end, dtype):
    out = []
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }'
             % (code, dtype, fid, start, end))
        e = W.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        if not e.get("nextPageTimestamp"):
            return out
        start = e["nextPageTimestamp"]


def abilities(code):
    q = '{ reportData { report(code: "%s") { masterData { abilities { gameID name } actors(type: "Player") { id name subType } } } } }' % code
    m = W.query(q)["reportData"]["report"]["masterData"]
    return {a["gameID"]: a["name"] for a in m["abilities"]}, {a["id"]: a["subType"] for a in m["actors"]}


out = []
for r in RES:
    if r["difficulty"] != "raid-finder":
        continue
    code, fid = r["code"], r["fight"]
    f = FIGHTS[code][str(fid)]
    t0 = f["startTime"]
    dmg = events(code, fid, t0 + LO, t0 + HI, "DamageTaken")
    deaths = events(code, fid, t0 + LO, t0 + HI, "Deaths")
    names, actors = abilities(code)
    rows = []
    for e in dmg:
        if e.get("type") != "damage" or e.get("targetID") not in actors:
            continue
        rows.append({"t": round((e["timestamp"] - t0) / 1000, 2), "target": e["targetID"], "spec": actors.get(e["targetID"]),
                     "ability": e.get("abilityGameID"), "name": names.get(e.get("abilityGameID")), "amount": e.get("amount", 0),
                     "absorbed": e.get("absorbed", 0), "unmitigated": e.get("unmitigatedAmount"), "x": e.get("x"), "y": e.get("y"), "tick": e.get("tick", False)})
    ds = [{"t": round((e["timestamp"] - t0) / 1000, 2), "target": e.get("targetID"), "spec": actors.get(e.get("targetID")),
           "killer": e.get("killingAbilityGameID"), "name": names.get(e.get("killingAbilityGameID"))} for e in deaths if e.get("type") == "death"]
    out.append({"code": code, "fight": fid, "size": r["size"], "kill": r["kill"], "submerges": r["submerges"], "damage": rows, "deaths": ds})
    print(code, fid, len(rows), len(ds), file=sys.stderr)
json.dump(out, open(sys.argv[1], "w"))
