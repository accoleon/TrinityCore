#!/usr/bin/env python3
"""The healer's distance to its tank over the first stand (stand to +SPAN_S), median per party and of the party medians
(reference Rq8vjW6TXLaMwYPA#1: 9.6 yd median, p10 3.8, p90 16.3 over 31-63 s).
Usage: ours_spot.py DB RUN SPAN_S SUFFIX..."""
import bisect, math, sqlite3, statistics, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); span = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
meds = []
for suf in sys.argv[4:]:
    h = inv["Kukokarn"[:12 - len(suf)] + suf]; tk = inv["Viadok"[:12 - len(suf)] + suf]
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, tk)).fetchone()[0]
    if not st:
        continue
    P = {g: db.execute("SELECT t, x, y FROM event WHERE run_id=? AND guid=? AND t BETWEEN ? AND ? AND x IS NOT NULL ORDER BY t", (run, g, st, st + span)).fetchall() for g in (h, tk)}
    tt = [r[0] for r in P[tk]]; d = []
    for t, x, y in P[h]:
        i = bisect.bisect_left(tt, t)
        c = [P[tk][j] for j in (i - 1, i) if 0 <= j < len(tt)]
        if c:
            e = min(c, key=lambda e: abs(e[0] - t))
            if abs(e[0] - t) < 1000:
                d.append(math.hypot(x - e[1], y - e[2]))
    if d:
        meds.append(statistics.median(d))
print(f"healer-tank distance, party medians: {' '.join(f'{m:.1f}' for m in meds)}; median {statistics.median(meds):.1f} yd (reference 9.6)")
