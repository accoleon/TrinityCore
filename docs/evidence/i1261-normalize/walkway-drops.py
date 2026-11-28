#!/usr/bin/env python3
"""Item 1261: count the drops on the Den of Nalorakk walkway in a Server.log (ChaseDrop / NormalizeMove, logger mmaps.chasedrop).

walkway box: x 4880-5060, y -4900..-4800. A drop is a mover standing above z -45 whose chase path holds a point below z -45,
or a NormalizePath point whose navmesh z was above -45 and was moved below -45."""
import re, sys
from collections import Counter
box = lambda x, y: 4880 <= x <= 5060 and -4900 <= y <= -4800
num = r'(-?[\d.]+)'
cd = re.compile(r'ChaseDrop mover=(.+?) \((\S+)\) at \(' + num + ',' + num + ',' + num + r'\) .* pts=((?:\([^)]*\))+) nav=')
nm = re.compile(r'NormalizeMove mover=(.+?) \((\S+)\) at \(' + num + ',' + num + ',' + num + r'\) pt=\d+/\d+ \(' + num + ',' + num + r'\) navZ=' + num + r' (?:search=-?[\d.]+ )?-> ' + num + r'(?: (\w+))?')
chase, norm, normAll, how = Counter(), Counter(), 0, Counter()
for line in open(sys.argv[1], errors='replace'):
    m = cd.search(line)
    if m:
        x, y, z = map(float, m.group(3, 4, 5))
        if z > -45 and box(x, y):
            pts = [tuple(map(float, p.split(','))) for p in re.findall(r'\(([^)]*)\)', m.group(6))]
            if any(p[2] < -45 for p in pts):
                chase[m.group(1)] += 1
        continue
    m = nm.search(line)
    if m:
        normAll += 1
        if m.group(10) and box(*map(float, m.group(6, 7))):
            how[m.group(10)] += 1
        x, y, navz, after = map(float, m.group(6, 7, 8, 9))
        if box(x, y) and navz > -45 and after < -45:
            norm[m.group(1)] += 1
print(f"chase_drop_below_-45 {sum(chase.values())} {dict(chase)}")
print(f"normalize_drop_below_-45 {sum(norm.values())} {dict(norm)}")
print(f"normalize_moves_all {normAll}")
print(f"normalize_walkway_outcome {dict(how)}")
