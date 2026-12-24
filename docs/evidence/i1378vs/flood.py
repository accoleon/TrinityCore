#!/usr/bin/env python3
"""The navmesh polygons of the zone reachable on foot from its graveyards, friendly camps, standing spawns and hunt points: flood.py <work dir>"""
import os, pickle, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import geo
os.chdir(sys.argv[1])
def rows(f, *c): return [tuple(float(l.split('\t')[k]) for k in c) for l in open(f).read().split('\n')[1:] if l]
STARTS = [(1587.07, -1179.55, -177.972), (905.922, -754.808, -177.127), (1647.85, 493.361, -186.453), (1662.43, 1427.18, -0.07), (537.378, 669.594, -277.217)]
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
