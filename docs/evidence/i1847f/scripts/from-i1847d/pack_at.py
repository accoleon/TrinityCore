#!/usr/bin/env python3
"""Bots by x band at 164.9 s (before the Submerge escape) and 168.3 s (the landing), per Twin Fangs pull.
Usage: pack_at.py <bots-events.sqlite> <encounter,...>"""
import sqlite3, sys, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
def band(x): return "x>=680" if x >= 680 else "665-680" if x >= 665 else "650-665" if x >= 650 else "<650"
tot = {164.9: collections.Counter(), 168.3: collections.Counter()}
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    out = []
    for at in (164.9, 168.3):
        c = collections.Counter()
        for g, in con.execute("select guid from encounter_player where encounter=?", (eid,)):
            r = con.execute("select x from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, o + int(at * 1000) - 3000, o + int(at * 1000))).fetchone()
            if r: c[band(r[0])] += 1
        tot[at].update(c); out.append(f"{at}s {dict(sorted(c.items()))}")
    print(eid, "; ".join(out))
print("all", "; ".join(f"{k}s {dict(sorted(v.items()))}" for k, v in tot.items()))
