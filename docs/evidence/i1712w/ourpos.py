#!/usr/bin/env python3
"""Per player of a pull: position at given times (last event position at or before each). usage: ourpos.py SQLITE ENC T [T...]"""
import sys, sqlite3
db, enc, ts = sys.argv[1], int(sys.argv[2]), [float(x) for x in sys.argv[3:]]
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
opened = c.execute('select opened_ms from encounter where id=?', (enc,)).fetchone()[0]
print('%-15s %-7s %-14s' % ('player', 'role', 'class') + ''.join('%16s' % ('t=%g' % t) for t in ts))
for g, n, r, cl in c.execute('select guid,name,role,coalesce(spec,"") from encounter_player where encounter=? order by role,name', (enc,)).fetchall():
    out = []
    for t in ts:
        p = c.execute('select x,y from event where guid=? and t<=? and t>=? and x is not null order by t desc limit 1', (g, opened + t * 1000, opened + (t - 5) * 1000)).fetchone()
        out.append('(%5.1f,%6.1f)' % p if p else '-')
    print('%-15s %-7s %-14s' % (n, r, cl) + ''.join('%16s' % o for o in out))
