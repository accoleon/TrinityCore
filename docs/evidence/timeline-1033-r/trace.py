#!/usr/bin/env python3
"""trace.py DB MEMBER T_MS [BEFORE_MS]: the member's samples (hp, projected, lowest, deadly, parts) in the window before T."""
import sqlite3, json, sys
db, m, t0 = sys.argv[1], sys.argv[2], int(sys.argv[3]); b = int(sys.argv[4]) if len(sys.argv) > 4 else 8000
for t, p in sqlite3.connect(db).execute("select t,payload from event where type='sample' and t between ? and ? order by t", (t0 - b, t0 + 300)):
    j = json.loads(p)
    if j['member'] == m:
        print("%6d hp %5.1f proj %6.1f low %6.1f deadly %d  %s" % (t - t0, j['hp_pct'], j['projected_pct'], j['lowest_pct'], j['deadly'], j.get('heal_parts', '')[:110]))
