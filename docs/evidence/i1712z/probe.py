#!/usr/bin/env python3
"""Enemy count probe (Combat/rotation/enemy_count) per spec, gate kind and range, on the twins only:
samples, mean count now, mean count the earlier search gave, % samples where they differ, mean 2D distance to the victim.

Usage: probe.py <bots-events.sqlite> <enc,enc,...> [victim entries, default 257361,257368]
"""
import sqlite3, sys, json, collections
f, encs = sys.argv[1], [int(x) for x in sys.argv[2].split(',')]
victims = {int(x) for x in (sys.argv[3] if len(sys.argv) > 3 else '257361,257368').split(',')}
db = sqlite3.connect(f'file:{f}?immutable=1', uri=True)
spec = {}
win = []
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    win.append((o, c))
    for g, s in db.execute('select guid, spec from encounter_player where encounter=?', (e,)):
        spec[g] = s
agg = collections.defaultdict(lambda: [0, 0, 0, 0, 0.0, collections.Counter()])
for g, t, p in db.execute("select guid, t, payload from event where subsystem='Combat' and feature='rotation' and type='enemy_count'"):
    if g not in spec or not any(o <= t <= c for o, c in win):
        continue
    d = json.loads(p)
    if d['victim_entry'] not in victims:
        continue
    k = (spec[g], 'target' if d['target'] else 'self', d['range'])
    a = agg[k]
    a[0] += 1; a[1] += d['count']; a[2] += d['legacy']; a[3] += d['count'] != d['legacy']; a[4] += d['victim_dist2d']
    a[5][(d['legacy'], d['count'])] += 1
print('spec  gate    range  n     count  legacy  differ%  victim_dist2d  (legacy,count):n')
for k in sorted(agg):
    a = agg[k]
    print(f"{k[0]:5} {k[1]:6} {k[2]:5.0f} {a[0]:5} {a[1]/a[0]:6.2f} {a[2]/a[0]:7.2f} {100*a[3]/a[0]:7.1f} {a[4]/a[0]:13.1f}  " + ' '.join(f"{lc}:{n}" for lc, n in a[5].most_common(4)))
