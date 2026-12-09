import sys, os
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
w = wcl.Wcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
for code in sys.argv[1:]:
    r = w.query('{ reportData { report(code: "%s") { fights { id encounterID name difficulty kill startTime endTime } } } }' % code)
    fights = r["data"]["reportData"]["report"]["fights"] if "data" in r else r["reportData"]["report"]["fights"]
    i = next(k for k, f in enumerate(fights) if f["encounterID"] == 3470 and f["difficulty"] == 1)
    ids = []
    for f in fights[:i][::-1]:
        if f["encounterID"]: break
        ids.append(f["id"])
    if not ids: print(code, "no trash"); continue
    q = '{ reportData { report(code: "%s") { fights(fightIDs: [%s]) { id name startTime endTime enemyNPCs { gameID instanceCount } } masterData { actors(type: "NPC") { id gameID name } } } } }' % (code, ",".join(map(str, ids)))
    r2 = w.query(q)
    rep = (r2.get("data") or r2)["reportData"]["report"]
    names = {a["id"]: (a["gameID"], a["name"]) for a in rep["masterData"]["actors"]}
    for f in rep["fights"]:
        en = sorted((names.get(e.get("id"), (e["gameID"], "?"))[1] if False else e["gameID"], e["instanceCount"]) for e in f["enemyNPCs"])
        nm = {a["gameID"]: a["name"] for a in rep["masterData"]["actors"]}
        print(code, f["id"], f["name"], round((f["endTime"]-f["startTime"])/1000), [(g, nm.get(g), c) for g, c in en])
