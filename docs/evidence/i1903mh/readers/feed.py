#!/usr/bin/env python3
"""feed.py LOG.json OURS.json: the creatures of each stored run (first hit, last hit, damage taken, wave, boss) as replay.cpp reads them."""
import sys, json
for f in sys.argv[1:]:
    for r in json.load(open(f)):
        if f.endswith('ours.json') and r['run'][:2] not in ('ks', 'ky'): continue
        life = [v for v in r['life'] if v[2] > 100000]; dmg = sum(v[2] for v in life); ex = 0.0
        for t in range(int(r['end']) + 1): ex += sum(1 for v in life if v[0] <= t <= v[1]) ** .6
        print('run', r['run'], r.get('level', 24), dmg / ex, int(r['end']), len(life))
        for v in sorted(life):
            w = max([i for i, x in enumerate(r['waves']) if x[0] <= v[0] + .01], default=0)
            boss = any(x[3] and abs(x[0] - v[0]) < .2 for x in r['waves']) and v[2] > 1.5e8 or any(e[0] - 3 <= v[0] <= e[0] + 3 and v[1] - v[0] > 40 and v[2] > 1e8 for e in r.get('enc', []))
            print(v[0], v[1], v[2], w + 1, int(boss))
