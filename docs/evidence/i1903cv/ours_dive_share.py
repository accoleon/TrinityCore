#!/usr/bin/env python3
"""Razor Dive 1238439 damage taken (health removed + absorbed) per member role from each party's first stand over SPAN_S,
pooled, and the dives landed per role (a dive = the first tick of one Striker on one member after 5 s without one).
Reference (Rq8vjW6TXLaMwYPA#1, 32 s): healer share 36% of the dive damage; 24 stored runs: healer 27% of the dives.
Usage: ours_dive_share.py DB RUN SPAN_S SUFFIX..."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); span = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
ROLE = {"Viadok": "tank", "Kukokarn": "healer", "Tuflashor": "dps", "Tretrarreis": "dps", "Saedragliax": "dps"}
dmg, dives = collections.Counter(), collections.Counter()
for suf in sys.argv[4:]:
    g = {b: inv.get(b[:12 - len(suf)] + suf) for b in ROLE}
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, g["Viadok"])).fetchone()[0]
    if not st:
        continue
    for b, x in g.items():
        last = {}
        for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND json_extract(payload,'$.spell')=1238439 AND t>=? AND t<=? ORDER BY t", (run, x, st, st + span)):
            d = json.loads(p)
            dmg[ROLE[b]] += d.get("health_removed", 0) + d.get("absorbed", 0)
            src = d.get("source_guid")
            if t - last.get(src, -99999) > 5000:
                dives[ROLE[b]] += 1
            last[src] = t
tot = sum(dmg.values()) or 1; nd = sum(dives.values()) or 1
for r in ("healer", "dps", "tank"):
    print(f"  {r}: damage share {100 * dmg[r] / tot:.0f}%, dives {dives[r]} ({100 * dives[r] / nd:.0f}%)")
