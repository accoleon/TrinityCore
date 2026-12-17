"""Twin Fangs raid finder: player damage done to each twin per second around the first submerge (Warcraft Logs)."""
import sys, json, collections
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=60)
FIGHTS = json.load(open("/home/accoleon/wowmidnight/build/twin-fangs-timings/fights_cache.json"))
RES = json.load(open("/home/accoleon/wowmidnight/docs/evidence/i1712/wcl-submerge/results.json"))
def events(code, fid, start, end, dtype, host="Friendlies", extra=""):
    out = []
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'
             % (code, dtype, host, fid, start, end, extra))
        e = W.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        if not e.get("nextPageTimestamp"): return out
        start = e["nextPageTimestamp"]
for r in RES:
    if r["difficulty"] != "raid-finder": continue
    code, fid = r["code"], r["fight"]; t0 = FIGHTS[code][str(fid)]["startTime"]
    casts = events(code, fid, t0 + 155000, t0 + 175000, "Casts", host="Enemies", extra=", abilityID: 1308556")
    sub = sorted({round((e["timestamp"] - t0) / 1000, 1) for e in casts if e.get("type") in ("begincast", "cast")})
    dmg = [e for e in events(code, fid, t0 + 155000, t0 + 178000, "DamageDone") if e.get("type") == "damage"]
    tot = collections.Counter(e["targetID"] for e in dmg)
    twins = [t for t, _ in tot.most_common(2)]
    line = f"{code}#{fid} submerge casts {sub}:"
    for tw in twins:
        per = collections.Counter(int((e["timestamp"] - t0) / 1000) for e in dmg if e["targetID"] == tw)
        line += f"\n   target {tw}: " + " ".join(f"{s}:{per.get(s,0)}" for s in range(158, 176))
    print(line, flush=True)
