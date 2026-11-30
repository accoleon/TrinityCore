#!/usr/bin/env python3
"""Item 1301 tally over a bots-events sqlite: per follower, the cut teleports, the repeats (consecutive
`Group.follow.unstick why=cut mode=teleport` rows < 30000 ms apart with anchor_yd < 5), the `mode=hold` rows, and every
`Travel.underworld.recovered` row.
usage: cut-tally.py <bots-events.sqlite> [since_ms [until_ms]]"""
import sqlite3, sys

db, since = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 0
until = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = c.execute("""
WITH r AS (SELECT e.guid, e.t, json_extract(e.payload,'$.anchor_yd') ay FROM event e
           WHERE e.subsystem='Group' AND e.feature='follow' AND e.type='unstick' AND e.t>=? AND e.t<?
             AND json_extract(e.payload,'$.why')='cut' AND json_extract(e.payload,'$.mode')='teleport'),
     l AS (SELECT guid, t, ay, LAG(t) OVER (PARTITION BY guid ORDER BY t) pt FROM r)
SELECT b.name, COUNT(*), SUM(pt IS NOT NULL AND t-pt<30000 AND ay<5) FROM l JOIN bot b ON b.guid=l.guid GROUP BY 1 ORDER BY 1""",
                 (since, until)).fetchall()
total = sum(r[1] for r in rows)
repeats = sum(r[2] or 0 for r in rows)
print(f"cut_teleports_total {total} repeats_under5_within30s {repeats}")
for r in rows:
    print(f"  {r[0]} cut_teleports {r[1]} repeats {r[2]}")
print("holds:")
for r in c.execute("""SELECT e.t, b.name, json_extract(e.payload,'$.reason'), round(json_extract(e.payload,'$.anchor_yd'),1),
       json_extract(e.payload,'$.anchor'), json_extract(e.payload,'$.anchor_path_type'), round(e.x,1), round(e.y,1), round(e.z,1)
       FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Group' AND e.feature='follow' AND e.type='unstick'
       AND json_extract(e.payload,'$.mode')='hold' AND e.t>=? AND e.t<? ORDER BY e.t""", (since, until)):
    print("  ", *r)
print("underworld:")
for r in c.execute("""SELECT e.t, b.name, json_extract(e.payload,'$.kind'), json_extract(e.payload,'$.trigger'),
       json_extract(e.payload,'$.method'), json_extract(e.payload,'$.from'), json_extract(e.payload,'$.to'),
       round(json_extract(e.payload,'$.nearest_poly_dist'),2), json_extract(e.payload,'$.teleported')
       FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Travel' AND e.feature='underworld' AND e.type='recovered'
       AND e.t>=? AND e.t<? ORDER BY e.t""", (since, until)):
    print("  ", *r)
