#!/usr/bin/env python3
"""Fetch the reference's (Rq8vjW6TXLaMwYPA#1) friendly DamageDone, Healing, DamageTaken and Casts events of two windows
(the first Spirit of Hunger pull 21-62 s, route pull 10/11/12 + Spirit pack 114-160 s) through tools/lib/wcl.py (cached)
and write them as one JSON (time in s from the pull, actor names resolved). Usage: ref_fetch.py OUT.json"""
import json, os, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
WINDOWS = {"spirit1": (21, 62), "pull10": (114, 160)}
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
actors = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType petOwner gameID } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
names = {a["id"]: (a["subType"] + "-" + a["name"] if a["type"] == "Player" else a["name"]) for a in actors["actors"]}
abil = {a["gameID"]: a["name"] for a in actors["abilities"]}
pets = {a["id"]: a["petOwner"] for a in actors["actors"] if a.get("petOwner")}
out = {"names": {str(k): v for k, v in names.items()}, "abilities": {str(k): v for k, v in abil.items()}, "pets": {str(k): v for k, v in pets.items()}, "windows": {}}
for key, (a, b) in WINDOWS.items():
    win = {}
    for dt in ("DamageDone", "Healing", "DamageTaken", "Casts", "Buffs"):
        ev, start = [], T0 + a * 1000
        while True:
            q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }'
                 % (CODE, dt, FID, start, T0 + b * 1000))
            e = w.query(q)["reportData"]["report"]["events"]
            ev += e["data"]; start = e.get("nextPageTimestamp")
            if not start: break
        for x in ev: x["t_s"] = (x["timestamp"] - T0) / 1000
        win[dt] = ev
        print(key, dt, len(ev), file=sys.stderr)
    out["windows"][key] = win
json.dump(out, open(sys.argv[1], "w"))
