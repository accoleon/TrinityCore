import sys, json
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
from pathlib import Path
import wcl
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40)
out = {}
for ref in sys.argv[1:]:
    code, fid = ref.split("#"); fid = int(fid)
    f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id startTime endTime } masterData { actors(type: "Player") { id name subType icon } abilities { gameID name } } } } }' % (code, fid))
    rep = f["reportData"]["report"]; fight = rep["fights"][0]
    names = {a["id"]: a for a in rep["masterData"]["actors"]}
    ab = {a["gameID"]: a["name"] for a in rep["masterData"]["abilities"]}
    ev = w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: CombatantInfo, startTime: %d, endTime: %d, limit: 1000) { data nextPageTimestamp } } } }' % (code, fid, fight["startTime"], fight["endTime"]))
    rows = []
    for e in ev["reportData"]["report"]["events"]["data"]:
        a = names.get(e.get("sourceID"), {})
        rows.append(dict(name=a.get("name"), icon=a.get("icon"), auras=[dict(id=x.get("ability"), source=x.get("source"), name=ab.get(x.get("ability"))) for x in e.get("auras", [])]))
    # potions/other casts in fight: casts of items via Casts table filtered later
    out[ref] = dict(fight=fight, players=rows)
json.dump(out, sys.stdout, indent=1)
