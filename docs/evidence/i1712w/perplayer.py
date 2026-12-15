#!/usr/bin/env python3
"""Per dealer of a pull: damage rate in two spans, share on Spawn of Vexhul, yards moved, hazard orders, rotation gates.
usage: perplayer.py SQLITE SERVERLOG ENC A0-A1 B0-B1"""
import sys, sqlite3, json, math, re, collections
db, slog, enc = sys.argv[1], sys.argv[2], int(sys.argv[3])
(a0, a1), (b0, b1) = [tuple(float(v) for v in s.split('-')) for s in sys.argv[4:6]]
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
inst, opened = c.execute('select instance_id, opened_ms from encounter where id=?', (enc,)).fetchone()
carriers, spit = set(), collections.Counter()
for l in open(slog, errors='replace'):
    m = re.search(r'\[3421 t=([0-9.]+)s i%d\] Ithraz \(\d+\) casts 1290814 Coiling Ichor on (\S+)' % inst, l)
    if m and b0 - 2 <= float(m.group(1)) <= b1: carriers.add(m.group(2))
    m = re.search(r'\[3421 t=([0-9.]+)s i%d\] Spawn of Vexhul \(\d+\) casts 1293295 Corrosive Spit on (\S+)' % inst, l)
    if m and b0 <= float(m.group(1)) <= b1: spit[m.group(2)] += 1
A, B = opened + b0 * 1000, opened + b1 * 1000
rows = []
for g, n, r in c.execute('select guid,name,role from encounter_player where encounter=? order by role,name', (enc,)).fetchall():
    if r in ('tank', 'healer'): continue
    def dmg(t0, t1, spawn=None):
        q = "select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and feature='damage' and type='done' and t between ? and ?"
        if spawn: q += " and json_extract(payload,'$.target')='Spawn of Vexhul'"
        return c.execute(q, (g, opened + t0 * 1000, opened + t1 * 1000)).fetchone()[0] / (t1 - t0) / 1000
    pts = c.execute('select t,x,y from event where guid=? and t between ? and ? and x is not null order by t', (g, A, B)).fetchall()
    mv = sum(min(math.hypot(q[1] - p[1], q[2] - p[2]), 40) for p, q in zip(pts, pts[1:]))
    haz = collections.Counter('%s:%s' % x for x in c.execute("select json_extract(payload,'$.what'), json_extract(payload,'$.source') from event where guid=? and feature='avoid' and type='hazard' and json_extract(payload,'$.what') not in ('clear') and t between ? and ?", (g, A, B)))
    gates = collections.Counter(x for (x,) in c.execute("select coalesce(json_extract(payload,'$.gate'),json_extract(payload,'$.result')) from event where guid=? and feature='rotation' and type in ('cast','cast_refused') and json_extract(payload,'$.what') is not 'cast' and t between ? and ?", (g, A, B)))
    ra, rb, rs = dmg(a0, a1), dmg(b0, b1), dmg(b0, b1, True)
    rows.append((ra, '%-1s%-14s %5.0f -> %5.0f (%.2f) spawn %4.0f  moved %5.1f  hit-by-spit %d  haz %s  gates %s' % (
        '*' if n in carriers else ' ', n, ra, rb, rb / ra if ra else 0, rs, mv, spit[n], dict(haz.most_common(3)), dict(gates.most_common(3)))))
for _, s in sorted(rows, reverse=True): print(s)
