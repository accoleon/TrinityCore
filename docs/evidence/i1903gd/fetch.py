"""fetch.py: the healer-relevant events of the further +25 runs with a Restoration Shaman into the Warcraft Logs response cache (GuardedWcl, 100 points kept)"""
import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=100)
for code, fight in (("7gZwzt2h9YMVcFTQ", 4), ("2hWPTdbq1fjvVR6H", 24)):
    f = W.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id name startTime endTime keystoneLevel dungeonPulls { name encounterID startTime endTime kill } } } } }' % (code, fight))["reportData"]["report"]["fights"][0]
    m = W.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID petOwner } abilities { gameID name } } } } }' % code)
    p = W.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) } } }' % (code, fight))
    print(code, f["keystoneLevel"], (f["endTime"] - f["startTime"]) / 1000, [(x["name"], x["encounterID"]) for x in f["dungeonPulls"] if x["encounterID"]])
    for dt in ("DamageDone", "Casts", "DamageTaken", "Healing"):
        at, n = f["startTime"], 0
        while at:
            r = W.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, fight, at, f["endTime"]))["reportData"]["report"]["events"]
            n += len(r["data"]); at = r["nextPageTimestamp"]
        print(dt, n, W.points_line(), flush=True)
