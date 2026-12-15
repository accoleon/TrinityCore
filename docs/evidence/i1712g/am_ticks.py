"""Arcane Missiles 7268 waves per pull set: waves by target count, the median primary and splash hit, waves per player-minute.
usage: am_ticks.py <bots-events.sqlite> <enc,enc,...>"""
import sqlite3, json, collections, statistics, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
g = collections.defaultdict(list); secs = 0; mages = 0
for e in encs:
    o, c = db.execute('select opened_ms,ended_ms from encounter where id=?', (e,)).fetchone()
    ps = [r[0] for r in db.execute('select guid from encounter_player where encounter=? and spec=62', (e,))]
    mages += len(ps); secs += (c - o) / 1000 * len(ps)
    for guid, t, pl in db.execute("select guid,t,payload from event where feature='damage' and type='done' and t between ? and ? and payload like '%%\"spell\":7268,%%' and guid in (%s)" % ','.join(map(str, ps)), (o, c)):
        j = json.loads(pl); g[(guid, t)].append(j['amount'])
cnt = collections.Counter(len(v) for v in g.values())
one = [v[0] for v in g.values() if len(v) == 1]
prim = [max(v) for v in g.values() if len(v) >= 2]; spl = [min(v) for v in g.values() if len(v) >= 2]
tot = sum(sum(v) for v in g.values())
print('pulls %s: %d mage-pulls, waves %d (%.1f per mage-minute), by target count %s' % (encs, mages, len(g), len(g) * 60 / secs, dict(cnt)))
print('median hit: alone %.0f, primary %.0f, splash %.0f; Arcane Missiles %.1f k/s per mage' % (
    statistics.median(one) if one else 0, statistics.median(prim) if prim else 0, statistics.median(spl) if spl else 0, tot / secs / 1e3))
