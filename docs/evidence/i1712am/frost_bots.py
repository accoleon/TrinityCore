"""Per Frost bot (spec 64) of each pull: k/s, and per spell k/s, hits, casts.
usage: frost_bots.py <sqlite> [enc ...]"""
import sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2:]] or [r[0] for r in db.execute('select id from encounter order by id')]
for e in encs:
    o, c, eid = db.execute('select opened_ms, ended_ms, encounter_id from encounter where id=?', (e,)).fetchone()
    secs = (c - o) / 1000
    for g, name in db.execute('select p.guid, b.name from encounter_player p join bot b on b.guid=p.guid where p.encounter=? and p.spec=64', (e,)):
        rows = db.execute("select spell, sum(amount), sum(hits) from encounter_spell where encounter=? and guid=? and kind='damage' group by spell order by 2 desc", (e, g)).fetchall()
        casts = dict(db.execute("select spell, hits from encounter_spell where encounter=? and guid=? and kind='cast'", (e, g)).fetchall())
        tot = sum(r[1] for r in rows)
        print('enc %d (%d) %-14s %.1f s  %6.1f k/s' % (e, eid, name, secs, tot / secs / 1e3))
        for sp, a, h in rows[:9]:
            print('    %-8d %6.1f k/s  hits %4d  per hit %7.0f' % (sp, a / secs / 1e3, h, a / max(h, 1)))
        print('    casts/min: ' + ' '.join('%d:%.1f' % (s, n * 60 / secs) for s, n in sorted(casts.items(), key=lambda x: -x[1])))
