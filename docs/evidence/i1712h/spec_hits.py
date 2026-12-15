"""Per (pet entry, spell) of one spec: k/s per player, hits per minute, damage per hit, crit %, pooled over a pull set.
usage: spec_hits.py <sqlite> <spec id> <encs> [<encs> ...]"""
import sqlite3, sys, collections
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
spec = int(sys.argv[2])
for arg in sys.argv[3:]:
    encs = [int(x) for x in arg.split(',')]
    amt = collections.Counter(); hits = collections.Counter(); crits = collections.Counter(); secs = 0.0; total = 0
    for e in encs:
        o, c = db.execute('select opened_ms,ended_ms from encounter where id=?', (e,)).fetchone()
        for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=?', (e, spec)):
            secs += (c - o) / 1000
            for src, sp, a, h, cr in db.execute("select source_entry,spell,amount,hits,crits from encounter_spell where encounter=? and guid=? and kind='damage'", (e, g)):
                amt[(src, sp)] += a; hits[(src, sp)] += h; crits[(src, sp)] += cr; total += a
    print('== spec %d pulls %s: %.1f k/s per player' % (spec, arg, total / secs / 1e3))
    for k, a in amt.most_common(12):
        print('  pet %-7s spell %-8s %7.1f k/s  hits/min %6.1f  per hit %8.0f  crit%% %5.1f' % (k[0] or '-', k[1], a / secs / 1e3, hits[k] * 60 / secs, a / max(hits[k], 1), 100 * crits[k] / max(hits[k], 1)))
