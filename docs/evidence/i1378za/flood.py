#!/usr/bin/env python3
"""The navmesh polygons of the zone reachable on foot from its graveyards: flood.py <work dir>"""
import os, pickle, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import geo
os.chdir(sys.argv[1])
STARTS = [(4327.96, -5850.12, 315.7), (3790.05, -6569.97, 278.4), (4020.17, -7882.38, 137.3), (4893.78, -7728.4, 24.1), (6316.86, -7599.76, 109.0), (6900.1, -7911.44, 17.2), (6680.79, -6894.66, 228.5)]
t = time.time(); lo = geo.M.world_to_recast((2300, -12600, 0)); hi = geo.M.world_to_recast((8400, -3600, 0))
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
