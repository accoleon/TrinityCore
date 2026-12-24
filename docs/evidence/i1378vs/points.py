#!/usr/bin/env python3
"""Hostile creatures within 150 yd and 300 yd of each hunt point, before and after the creature file: points.py <work dir> [rows.json]"""
import json, math, os, sys
os.chdir(sys.argv[1])
def rows(f): return [l.split('\t') for l in open(f).read().split('\n')[1:] if l]
P = [(float(r[0]), float(r[1])) for r in rows('points.tsv')]
before = [(float(r[2]), float(r[3])) for r in rows('existing.tsv') if int(r[6]) in (14, 16, 7, 190)]
after = before + ([(r[2], r[3]) for r in json.load(open(sys.argv[2]))] if len(sys.argv) > 2 else [])
C = [[sum(math.dist(p, s) < d for s in S) for p in P] for S in (before, after) for d in (150, 300)]
print('point\tbefore 150\tbefore 300\tafter 150\tafter 300')
for k, p in enumerate(P):
    print('%d %d\t%d\t%d\t%d\t%d' % (*p, C[0][k], C[1][k], C[2][k], C[3][k]))
for n, c in zip(('before 150', 'before 300', 'after 150', 'after 300'), C):
    print('%s: points with fewer than 3: %d of %d, with none: %d, median %d, total %d' % (n, sum(x < 3 for x in c), len(c), c.count(0), sorted(c)[len(c) // 2], sum(c)))
