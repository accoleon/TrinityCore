#!/usr/bin/env python3
"""Per party: creatures killed by the party from the first chained gather's stand (first `pull chain result=stand` row)
to +15 s and +30 s (Combat.damage.done rows with killed=true, distinct target guids), and the pack size at the begin row.
Usage: kills.py DB RUN [--skip sfx,sfx]"""
import json, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(",")) if len(sys.argv) > 4 and sys.argv[3] == "--skip" else set()
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = c.execute("""SELECT substr(b.name,-2), min(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=? AND e.feature='pull'
  AND e.type='chain' AND json_extract(e.payload,'$.result')='stand' GROUP BY 1""", (run,)).fetchall()
print("party killed@+15 killed@+30")
k15s, k30s = [], []
for sfx, st in sorted(rows):
    def killed(span):
        return c.execute("""SELECT count(DISTINCT json_extract(e.payload,'$.target_guid')) FROM event e JOIN bot b ON b.guid=e.guid
          WHERE e.run_id=? AND b.name LIKE ? AND e.feature='damage' AND e.type='done' AND json_extract(e.payload,'$.killed')=1
          AND json_extract(e.payload,'$.target_entry')>0 AND e.t BETWEEN ? AND ?""", (run, "%" + sfx, st, st + span)).fetchone()[0]
    k15, k30 = killed(15000), killed(30000)
    print(sfx, k15, k30, "(skipped)" if sfx in skip else "")
    if sfx not in skip:
        k15s.append(k15); k30s.append(k30)
if k15s:
    print(f"median {statistics.median(k15s)} {statistics.median(k30s)}  worst {min(k15s)} {min(k30s)}  n={len(k15s)}")
