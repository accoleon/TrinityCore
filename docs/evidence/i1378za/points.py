#!/usr/bin/env python3
"""Enemies within 150 yd and 300 yd of each hunt point, before and after: points.py <points.tsv> <before.tsv> <after.tsv>
points.tsv has x, y, z per point; the spawn files have x, y per spawn."""
import math, sys
def read(f): return [tuple(map(float, l.split('\t')[:2])) for l in open(f).read().split('\n')[1:] if l]
P, B, A = map(read, sys.argv[1:4])
rows = [[sum(math.dist(p, s) < r for s in spawns) for r in (150, 300) for spawns in (B, A)] for p in P]
print('    x      y  150 before after  300 before after')
for p, r in zip(P, rows):
    print('%5d %6d %10d %5d %11d %5d' % (*p, *r))
print('totals %22d %5d %11d %5d' % tuple(sum(r[k] for r in rows) for k in range(4)))
for k, name in enumerate(('150 yd before', '150 yd after', '300 yd before', '300 yd after')):
    c = sorted(r[k] for r in rows)
    print('%s: points with fewer than 3: %d of %d, median %d' % (name, sum(n < 3 for n in c), len(c), c[len(c) // 2]))
