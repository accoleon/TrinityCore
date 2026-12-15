"""Per-spec damage k/s per player, pooled, before (db A pulls) vs after (db B pulls). usage: xks.py A encs B encs"""
import sqlite3, sys, collections
def pool(path, encs):
    db = sqlite3.connect('file:%s?mode=ro' % path, uri=True)
    d = collections.Counter(); s = collections.Counter(); n = collections.Counter()
    for e in encs:
        o, c = db.execute('select opened_ms,ended_ms from encounter where id=?', (e,)).fetchone()
        for g, sp in db.execute('select guid,spec from encounter_player where encounter=?', (e,)):
            a = db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'", (e, g)).fetchone()[0]
            d[sp] += a; s[sp] += (c - o) / 1000; n[sp] += 1
    return d, s, n
b = pool(sys.argv[1], [int(x) for x in sys.argv[2].split(',')]); a = pool(sys.argv[3], [int(x) for x in sys.argv[4].split(',')])
print('%5s %7s %9s %9s %6s' % ('spec', 'n', 'before', 'after', 'ratio'))
for sp in sorted(set(b[0]) | set(a[0]), key=lambda k: -(a[0][k] / a[1][k] if a[1][k] else 0)):
    kb = b[0][sp] / b[1][sp] / 1e3 if b[1][sp] else 0; ka = a[0][sp] / a[1][sp] / 1e3 if a[1][sp] else 0
    print('%5d %3d/%-3d %8.1f %9.1f %6.2f' % (sp, b[2][sp], a[2][sp], kb, ka, ka / kb if kb else 0))
