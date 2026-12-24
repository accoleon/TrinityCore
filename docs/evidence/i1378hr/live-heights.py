#!/usr/bin/env python3
"""Loaded creatures against their spawn height: live-heights.py <migration.sql> <online bot on map 2694> [slice]"""
import re, subprocess, sys
rows = {}
for l in open(sys.argv[1]):
    m = re.match(r"\((999\d+),(\d+),2694,'0',([-\d.]+),([-\d.]+),([-\d.]+),[-\d.]+,\d+,([\d.]+)", l)
    if m: rows[int(m[1])] = (int(m[2]), float(m[5]))
g = sorted(rows); out = []
for i in range(0, len(g), 60):
    o = subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe', (sys.argv[3:] or ['i1378hr'])[0], 'console', '--max-bytes', '200000', '.bots unitpos %s 2694:0 %s' % (sys.argv[2], ' '.join(map(str, g[i:i + 60])))], capture_output=True, text=True).stdout
    out += [(int(a), int(b), int(c), float(z), int(k)) for a, b, c, z, k in re.findall(r'unitpos (\d+) entry (\d+) alive (\d) pos \([-\d.]+,[-\d.]+,([-\d.]+)\) combat (\d)', o)]
bad = [(a, b, 'spawn %.1f now %.1f' % (rows[a][1], z)) for a, b, c, z, k in out if c and abs(z - rows[a][1]) > 3]
print('spawned', len(rows), 'loaded', len(out), 'alive', sum(o[2] for o in out), 'in combat', sum(o[4] for o in out)); print('over 3 yd off the spawn height:', len(bad), bad)
