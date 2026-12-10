"""Per encounter: Fury white swings per minute (both hands), Rampage casts per minute, and the Windwalker's and the
Elemental's casts per minute and no-cast gaps over 2 s, from the slice's bots-events.sqlite (read-only).
usage: python3 -I pullfury.py <bots-events.sqlite> <encounter id>..."""
import collections, json, sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
for enc in map(int, sys.argv[2:]):
    t0, t1 = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (enc,)).fetchone()
    names = [n for (n,) in db.execute('SELECT name FROM encounter_player WHERE encounter=?', (enc,))]
    mins = (t1 - t0) / 60000
    out = []
    for n in names:
        if not n.startswith(('Hrwarr', 'Anders', 'Argyll')): continue
        rows = db.execute('SELECT e.t, e.feature, e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.t BETWEEN ? AND ? ORDER BY e.t', (n, t0, t1)).fetchall()
        casts = [t for t, f, ty, p in rows if f == 'rotation' and ty in ('cast_verified', 'cast_unverified', 'cast_miss')]
        gaps = sum(b - a for a, b in zip([t0] + casts, casts + [t1]) if b - a > 2000) / 1000
        if n.startswith('Hrwarr'):
            hands = collections.Counter(json.loads(p).get('hand') for t, f, ty, p in rows if f == 'damage' and ty == 'white')
            ramp = sum(1 for t, f, ty, p in rows if f == 'rotation' and ty in ('cast_verified', 'cast_unverified') and json.loads(p).get('spell') in (184367, '184367'))
            out.append('%s swings/min %.1f (main %.1f off %.1f), Rampage %.1f/min, casts/min %.1f, no-cast gaps over 2 s %.0f s' % (
                n, (hands['main'] + hands['off']) / mins, hands['main'] / mins, hands['off'] / mins, ramp / mins, len(casts) / mins, gaps))
        else:
            out.append('%s casts/min %.1f, no-cast gaps over 2 s %.0f s of %.0f s' % (n, len(casts) / mins, gaps, mins * 60))
    print('encounter %d (%.1f s): ' % (enc, mins * 60) + '; '.join(out))
