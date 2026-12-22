#!/usr/bin/env python3
"""Fetch (through tools/lib/wcl.py's response cache) the resource-carrying events of the Sentinel of Winter window of the stored
reference runs of the key levels given, and write one JSON per run: ref_fetch.py EVENTS_DIR OUT_DIR LEVEL[,LEVEL]"""
import glob, json, os, sys
sys.path.insert(0, "tools/lib")
import wcl
W = wcl.GuardedWcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs", reserve=300)
levels = {int(x) for x in sys.argv[3].split(",")}
for f in sorted(glob.glob("docs/reference/mplus/den-of-nalorakk/*.json")):
    d = json.load(open(f)); w = d["wcl"]
    if d["mythic_level"] not in levels: continue
    base = w["fight_start_ms"] - w["report_start_ms"]
    p = [p for p in d["pulls"] if p.get("wow_encounter_id") == 3208]
    if p: t0, t1 = p[0]["fight_start_s"], p[0]["fight_end_s"]
    else:
        ev = json.load(open("%s/%s_%s.json" % (sys.argv[1], w["report"], w["fight"])))["kills"][0]["events"]
        t0 = next(e["t_s"] for e in ev if e["ability"] == 1235548) - 7; t1 = max(e["t_s"] for e in ev if e["ability"] == 1235549) + 40
    lo, hi = int(base + t0 * 1000) - 8000, int(base + t1 * 1000) + 1000
    out = {"level": d["mythic_level"], "report": w["report"], "t0_ms": int(base + t0 * 1000), "len_s": t1 - t0, "events": []}
    m = W.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType petOwner } abilities { gameID name } } } } }' % w["report"])
    out["actors"] = m["reportData"]["report"]["masterData"]["actors"]; out["abilities"] = m["reportData"]["report"]["masterData"]["abilities"]
    for dt, host in (("DamageDone", "Friendlies"), ("DamageTaken", "Friendlies"), ("Casts", "Friendlies"), ("Casts", "Enemies"), ("Interrupts", "Friendlies"), ("Dispels", "Friendlies"), ("Deaths", "Friendlies"), ("Debuffs", "Friendlies")):
        s = lo
        while s:
            q = '{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (w["report"], dt, host, w["fight"], s, hi)
            r = W.query(q)["reportData"]["report"]["events"]
            for e in r["data"]: e["dt"] = dt + host[0]
            out["events"] += r["data"]; s = r["nextPageTimestamp"]
    json.dump(out, open("%s/pos_%02d.json" % (sys.argv[2], d["mythic_level"]), "w"))
    print(d["mythic_level"], len(out["events"]), W.points_line())
