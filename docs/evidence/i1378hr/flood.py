#!/usr/bin/env python3
"""The navmesh polygons of the zone reachable on foot from its graveyards, friendly camps, standing spawns and hunt points: flood.py <work dir>"""
import os, pickle, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import geo
os.chdir(sys.argv[1])
def rows(f, *c): return [tuple(float(l.split('\t')[k]) for k in c) for l in open(f).read().split('\n')[1:] if l]
STARTS = [(-24.0972,-1049.94,832.852),(-601.483,-1085.46,690.588),(-914.894,-1988.05,971.784),(-184.984,-1762.41,1045),(1063.77,-1233.28,1070.91),(1017.73,-97.8299,1210.18),(1291.05,657.856,1349.15),(-7.32639,710.413,1204.33),(-558.434,1037.86,1259.47),(-1348.62,1431.46,1117.31),(-1073.19,185.062,1172.37),(-440.582,116.306,1094.5)]
STARTS += rows('points.tsv', 0, 1, 2) + rows('hubs.tsv', 0, 1, 2) + rows('existing.tsv', 2, 3, 4)
t = time.time(); seen = set()
for x, y, z in STARTS:
    L = geo.layers(x, y)
    if not L: continue
    a = min(L, key=lambda l: abs(l[0] - z)); s = (a[2], a[3])
    if abs(a[0] - z) > 4 or s in seen: continue
    seen.add(s); st = [s]; n = len(seen)
    while st:
        (tx, ty), i = st.pop(); tile = geo.mm.tile(tx, ty)
        if not tile: continue
        for ox, oy, j in geo.mm._neighbours(tile, i):
            k = ((ox, oy), j)
            if k in seen or not geo.mm.tile(ox, oy): continue
            seen.add(k); st.append(k)
    if len(seen) - n > 500: print('from %d %d: %d more' % (x, y, len(seen) - n), flush=True)
pickle.dump(seen, open('reach.pkl', 'wb')); print(len(seen), time.time() - t)
for x, y, z in rows('points.tsv', 0, 1, 2):
    w = geo.liquid(x, y); tr = geo.terrain(x, y)
    print((x, y, z), 'terrain', tr and round(tr, 1), 'liquid', w, 'floors', [(round(l[0], 1), l[1], (l[2], l[3]) in seen) for l in geo.layers(x, y)])
