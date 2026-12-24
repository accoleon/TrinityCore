#!/usr/bin/env python3
"""The spawns of the migration against the ground: check-spawns.py <work dir> <rows.json>. Terrain and liquid from data/maps, floors from the navmesh."""
import json, os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
rows = json.load(open(sys.argv[2])); os.chdir(sys.argv[1]); import geo
from collections import Counter
FLOORS = json.load(open('floors.json'))
c = Counter(); bad = []
for g, i, x, y, z, *_r, name, src in rows:
    t = geo.terrain(x, y); L = [l[0] for l in geo.layers(x, y)]; w = geo.liquid(x, y); w = w[0] if w and w[0] > -500 else None
    f = min((abs(z - h) for h in L), default=99); up = [h for h in L if h > z + 1.5 and h < z + 60]
    dry = t is None or z >= t - 1.0
    sf = FLOORS.get('%.2f %.2f' % (x, y))
    k = 'on the terrain' if t is not None and abs(z - t) < 0.1 else 'on the floor' if f < 1.5 or sf and any(abs(z - h) < 0.5 for h, room in sf['floors']) else 'in water, off the floor' if w is not None and z < w else 'OFF the floor'
    c[k] += 1; c['under the terrain'] += not dry; c['another floor over it'] += bool(up)
    c['deeper than 1.2 yd in water'] += w is not None and w - z > 1.2
    q = geo.liquid(x, y); c['in magma or slime'] += bool(q and q[1] & 12 and q[0] > z - 0.5)
    if k == 'OFF the floor' or not dry: bad.append((g, i, name, round(x), round(y), round(z, 1), t and round(t, 1), [round(h, 1) for h in L]))
print(len(rows), dict(c)); [print(*b) for b in bad[:40]]
