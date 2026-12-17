"""Twin Fangs raid finder: player positions (from damage-taken events with resources) and the twins' positions around the first submerge."""
import sys, json, collections
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=60)
FIGHTS = json.load(open("/home/accoleon/wowmidnight/build/twin-fangs-timings/fights_cache.json"))
RES = json.load(open("/home/accoleon/wowmidnight/docs/evidence/i1712/wcl-submerge/results.json"))
def events(code, fid, start, end, dtype, host="Friendlies", extra=""):
    out = []
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, includeResources: true, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
             % (code, dtype, host, fid, start, end, extra))
        e = W.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        if not e.get("nextPageTimestamp"): return out
        start = e["nextPageTimestamp"]
out = []
for r in RES:
    if r["difficulty"] != "raid-finder": continue
    code, fid = r["code"], r["fight"]; t0 = FIGHTS[code][str(fid)]["startTime"]
    dmg = events(code, fid, t0 + 150000, t0 + 190000, "DamageTaken")
    deb = events(code, fid, t0, t0 + 200000, "Debuffs", extra=', abilityID: 1309471')
    casts = events(code, fid, t0 + 140000, t0 + 172000, "Casts", host="Enemies")
    out.append({"code": code, "fight": fid, "t0": t0, "dmg": [e for e in dmg if e.get("type") == "damage"], "slick_debuffs": deb, "enemy_casts": casts})
    print(code, fid, len(dmg), len(deb), len(casts), file=sys.stderr)
json.dump(out, open(sys.argv[1], "w"))
