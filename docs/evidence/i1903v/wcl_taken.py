"""Every damage event the reference Brewmaster (actor 1) took in The Hoardmonger window of Rq8vjW6TXLaMwYPA#1 (Warcraft Logs
DamageTaken events), saved as JSON. The window is the one i1903q's wcl_hits.py fetched (its JSON's `window`).
usage: wcl_taken.py REF_HITS_JSON OUT_JSON"""
import json, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl
code, fid = "Rq8vjW6TXLaMwYPA", 1
win = json.loads(Path(sys.argv[1]).read_text())["window"]
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40)
out, start = [], win[0]
while True:
    q = ('{ reportData { report(code: "%s") { events(dataType: DamageTaken, hostilityType: Friendlies, fightIDs: [%d], startTime: %s, endTime: %s, limit: 10000) { data nextPageTimestamp } } } }'
         % (code, fid, start, win[1]))
    e = w.query(q)["reportData"]["report"]["events"]
    out += [x for x in e["data"] if x.get("targetID") == 1]; start = e.get("nextPageTimestamp")
    if not start: break
Path(sys.argv[2]).write_text(json.dumps(dict(window=win, events=out)))
print(len(out), "events")
