#!/usr/bin/env python3
"""Per +24 party and melee damage dealer: from the first chained gather's stand row (`pull chain result=stand`) to +15 s,
the rotation casts on an enemy (cast_verified with a target entry), how many landed in melee reach (cast_distance <= 3 yd,
edge to edge), the first such cast, and the energy-capped casts (power_before at the spec's cap).
Usage: reach.py DB RUN [--skip sfx,sfx]"""
import sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(",")) if len(sys.argv) > 4 and sys.argv[3] == "--skip" else set()
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
stands = c.execute("""SELECT substr(b.name,-2), min(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=? AND e.feature='pull'
  AND e.type='chain' AND json_extract(e.payload,'$.result')='stand' GROUP BY 1""", (run,)).fetchall()
specs = {"Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
pool = {s: {"n": 0, "melee": 0, "first": []} for s in specs.values()}
print("party spec casts in_melee(<=3yd) first_melee_cast_s median_cast_yd")
for sfx, st in sorted(stands):
    if sfx in skip:
        continue
    for prefix, spec in specs.items():
        rows = c.execute("""SELECT e.t, json_extract(e.payload,'$.cast_distance') FROM event e JOIN bot b ON b.guid=e.guid
          WHERE e.run_id=? AND b.name=? AND e.feature='rotation' AND e.type='cast_verified'
          AND json_extract(e.payload,'$.target_entry')>0 AND e.t BETWEEN ? AND ? ORDER BY e.t""", (run, prefix + sfx, st, st + 15000)).fetchall()
        d = [r[1] for r in rows if r[1] is not None]
        mel = [r for r in rows if r[1] is not None and r[1] <= 3.0]
        first = (mel[0][0] - st) / 1000.0 if mel else None
        pool[spec]["n"] += len(d); pool[spec]["melee"] += len(mel)
        if first is not None:
            pool[spec]["first"].append(first)
        print(sfx, spec, len(d), len(mel), "-" if first is None else f"{first:.1f}", f"{statistics.median(d):.1f}" if d else "-")
print("pooled: spec casts in_melee share median_first_melee_cast_s")
for spec, p in pool.items():
    share = p["melee"] / p["n"] if p["n"] else 0
    print(spec, p["n"], p["melee"], f"{share:.2f}", f"{statistics.median(p['first']):.1f}" if p["first"] else "-")
