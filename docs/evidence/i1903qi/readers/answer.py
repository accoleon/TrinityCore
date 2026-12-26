#!/usr/bin/env python3
"""answer.py LOGS.json DB:RUN ... - the bearer's own answer: defensives and self heals pressed by seconds after the aura came, by how long it stood; and its lowest health."""
import sys, json, sqlite3, collections, statistics as st
from surge import logs, ours, D
DEF = {118038, 184364, 1966, 5277, 31224, 498, 642, 108271, 19236, 586, 47585, 45438, 342245, 414658, 235450, 104773, 108416, 48707, 48792, 61336, 22812, 47788, 5384, 186265, 264735, 403876, 23920, 190456, 97462, 55342, 185311, 5394, 202168, 184662, 48743, 871, 33206, 6262}
raw = json.load(open(sys.argv[1]))
def table(name, rows):
    for lab, f in (('stood under 2 s', lambda r: r[0] < 2), ('2 s and longer', lambda r: r[0] >= 2)):
        R = [r for r in rows if f(r)]; n = max(1, len(R))
        print(f'{name:12s} {lab:16s} auras {len(R):4d}', *[f'{a}: {sum(a0 <= x < b0 for r in R for x, s in r[1])/n:.2f}' for a, a0, b0 in (('-3..0', -3, 0), ('0..1', 0, 1), ('1..2', 1, 2), ('2..4', 2, 4), ('4..8', 4, 8))], 'none by 3 s', f'{100*sum(not any(-1.5 <= x < 3 for x, s in r[1]) for r in R)/n:.0f}%', 'most', collections.Counter(s for r in R for x, s in r[1] if 0 <= x < 4).most_common(7))
rows = []
for k in logs(sys.argv[1]):
    r = raw[k['name'][4:]]; C = [((e['timestamp']-r['t0'])/1000, e['sourceID'], e['abilityGameID']) for e in r['casts'] if e['type'] == 'cast' and e['abilityGameID'] in DEF]
    rows += [(a[1]-a[0], [(t-a[0], s) for t, q, s in C if q == a[2] and -3 <= t-a[0] < 8]) for a in k['auras']]
table('logs', rows); tot = []
for arg in sys.argv[2:]:
    p, run = arg.split(':'); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    for (i, s), k in zip(c.execute('select instance_id,started_ms from keystone_run where run_id=? order by id', (run,)).fetchall(), ours(arg)):
        C = [((t-s)/1000, g, json.loads(q).get('spell')) for t, g, q in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='rotation' and type='cast_verified'", (run, i))]
        C = [x for x in C if x[2] in DEF]
        tot += [(a[1]-a[0], [(t-a[0], z) for t, q, z in C if q == a[2] and -3 <= t-a[0] < 8]) for a in k['auras']]
table('ours', tot)
