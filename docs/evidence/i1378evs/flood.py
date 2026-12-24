#!/usr/bin/env python3
"""The navmesh polygons of the zone reachable on foot from its graveyards: flood.py <work dir>"""
import os, pickle, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import geo
os.chdir(sys.argv[1])
STARTS = [(9376.21, -3909.01, 48.3), (7803.98, -3428.51, 60), (6958.78, -3624.55, 70.3), (5930.8, -3482.78, 9.1), (5368.39, -4024.44, 27.8),
          (5216.33, -5005.27, 86.5), (5905.02, -5670.85, 215.5), (6197.66, -4335.91, 58.1), (7217.15, -4345.84, 118), (7569.73, -5170.35, 103), (7997.83, -4469.37, 26.9)]
t = time.time(); lo = geo.M.world_to_recast((3900, -8200, 0)); hi = geo.M.world_to_recast((10160, -2600, 0))
seen = set()
for x, y, z in STARTS:
    L = geo.layers(x, y)
    if not L: print('no floor at', x, y); continue
    a = min(L, key=lambda l: abs(l[0] - z)); s = (a[2], a[3])
    if s in seen: continue
    seen.add(s); st = [s]; n = len(seen)
    while st:
        (tx, ty), i = st.pop(); tile = geo.mm.tile(tx, ty)
        if not tile: continue
        for ox, oy, j in geo.mm._neighbours(tile, i):
            k = ((ox, oy), j)
            if k in seen: continue
            r = geo.mm.tile(ox, oy).ref
            if r.bmax[0] < min(lo[0], hi[0]) or r.bmin[0] > max(lo[0], hi[0]) or r.bmax[2] < min(lo[2], hi[2]) or r.bmin[2] > max(lo[2], hi[2]): continue
            seen.add(k); st.append(k)
    print('from %d %d: %d more' % (x, y, len(seen) - n), flush=True)
pickle.dump(seen, open('reach.pkl', 'wb')); print(len(seen), time.time() - t)
