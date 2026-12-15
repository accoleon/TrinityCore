"""Per spell over the given pulls: damage events, volleys (one source's events of the spell within 1 s),
distinct targets per volley, amount per hit, and the hits on each boss.
usage: hits.py <bots-events.sqlite> <enc,enc,...> [spell,spell,...]"""
import json, sqlite3, sys, collections, statistics
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2
_SN = DB2.open('SpellName')
def nm(i):
    try:
        r = _SN.id(int(i)); return (r.values.get('Name') or str(i))[:22] if r else str(i)
    except Exception: return str(i)
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
want = set(int(x) for x in sys.argv[3].split(',')) if len(sys.argv) > 3 else None
ev = collections.defaultdict(list)   # spell -> [(guid, t, target_guid, amount, entry)]
secs = 0
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    secs += (c - o) / 1000
    players = [g for (g,) in db.execute('select guid from encounter_player where encounter=?', (e,))]
    q = "select guid,t,payload from event where feature='damage' and type='done' and guid in (%s) and t between ? and ?" % ','.join('?' * len(players))
    for g, t, pl in db.execute(q, (*players, o, c)):
        j = json.loads(pl)
        s = int(j.get('spell') or 0)
        if want and s not in want: continue
        ev[s].append((g, t, j.get('target_guid'), j.get('amount', 0), j.get('target_entry')))
rows = []
for s, L in ev.items():
    L.sort(key=lambda r: (r[0], r[1]))
    vols = []; cur = None
    for g, t, tg, a, en in L:
        if cur and cur[0] == g and t - cur[1] <= 1000: cur[2].add(tg)
        else:
            cur = [g, t, {tg}]; vols.append(cur)
    tpv = statistics.mean(len(v[2]) for v in vols)
    amt = sum(r[3] for r in L)
    per = collections.Counter(r[4] for r in L)
    rows.append((amt, s, len(L), len(vols), tpv, amt / len(L), per))
rows.sort(reverse=True)
print('pulls %s, %.0f s' % (encs, secs))
print('%8s %-22s %7s %6s %6s %9s %9s  hits per entry' % ('spell', 'name', 'hits', 'vol', 't/vol', 'per hit', 'k/s'))
for amt, s, n, v, tpv, ph, per in rows[:60]:
    print('%8d %-22s %7d %6d %6.2f %9.0f %9.1f  %s' % (s, nm(s), n, v, tpv, ph, amt / secs / 1e3, dict(per.most_common(3))))
