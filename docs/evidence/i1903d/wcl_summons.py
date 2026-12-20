#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""The enemy summon events of the reference fight (Rq8vjW6TXLaMwYPA#1) whose target is one of the given creature entries:
time, the summoning unit's entry and name, the ability. usage: wcl_summons.py ENTRY[,ENTRY...]"""
import collections, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl as wcllib

CODE, FID = "Rq8vjW6TXLaMwYPA", 1
want = {int(x) for x in sys.argv[1].split(",")}

class W(wcllib.GuardedWcl):
    error = RuntimeError
    budget_error = RuntimeError

w = W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"), reserve=40, wait=False, log=lambda m: print(m, file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
f = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (CODE, FID))["fights"][0]
md = rep('{ reportData { report(code: "%s") { masterData { actors { id gameID name type } abilities { gameID name } } } } }' % CODE)["masterData"]
actors = {a["id"]: a for a in md["actors"]}
abil = {a["gameID"]: a["name"] for a in md["abilities"]}
out, start = [], f["startTime"]
while start:
    e = rep('{ reportData { report(code: "%s") { events(dataType: Summons, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }'
            % (CODE, FID, start, f["endTime"]))["events"]
    out += e["data"]; start = e.get("nextPageTimestamp")
seen = collections.Counter()
for e in out:
    t = actors.get(e.get("targetID"), {})
    if t.get("gameID") not in want:
        continue
    s = actors.get(e.get("sourceID"), {})
    seen[(t.get("gameID"), t.get("name"), s.get("gameID"), s.get("name"), e.get("abilityGameID"), abil.get(e.get("abilityGameID")))] += 1
    print(f'{(e["timestamp"] - f["startTime"]) / 1000:8.1f}  {t.get("name")} ({t.get("gameID")}) <- {s.get("name")} ({s.get("gameID")}) ability {e.get("abilityGameID")} {abil.get(e.get("abilityGameID"))}')
print("--")
for k, n in seen.items():
    print(n, *k)
