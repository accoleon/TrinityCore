"""Per Holy Paladin of one encounter: rotation cast lines (spell, line counts), idle why counts, not_cast gates."""
import sqlite3, sys, json, collections
db, enc = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
o, e = c.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
for g, name, act, pres in c.execute("select guid, name, active_ms, present_ms from encounter_player where encounter=? and spec=65", (enc,)).fetchall():
    gl = c.execute('select guid from bot where name=?', (name,)).fetchone()
    print(f"== {name} active {act/1000:.1f}/{pres/1000:.1f} s")
    casts = collections.Counter(); idle = collections.Counter(); idle_t = collections.Counter(); nc = collections.Counter()
    last = None
    rows = c.execute("select t, type, payload from event where guid=? and subsystem='Combat' and feature='rotation' and t between ? and ? order by t", (gl[0], o, e)).fetchall()
    for t, typ, p in rows:
        try: d = json.loads(p)
        except Exception: continue
        if typ == 'cast' and d.get('what') in ('cast', 'moving_cast'):
            casts[(d.get('spell'), d.get('line'))] += 1
        elif typ == 'cast' and d.get('what') == 'not_cast':
            nc[(d.get('spell'), d.get('gate'))] += 1
        elif typ == 'idle':
            idle[(d.get('why'), d.get('spell'), d.get('line'), d.get('moving'))] += 1
    print(' casts (spell, line):', sorted(casts.items(), key=lambda x: -x[1])[:25])
    print(' not_cast:', nc.most_common(10))
    print(' idle (why, spell, line, moving):')
    for k, n in idle.most_common(12): print('   ', n, k)
