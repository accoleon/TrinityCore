#!/usr/bin/env python3
"""Enemies within 150 yd of each hunt point: points.py <points.tsv> <spawns.tsv of x, y> [<spawns.tsv> ...]"""
import math, sys
P = [tuple(map(float, l.split('\t')[:2])) for l in open(sys.argv[1]).read().split('\n')[1:] if l]
S = [[tuple(map(float, l.split('\t')[:2])) for l in open(f).read().split('\n')[1:] if l] for f in sys.argv[2:]]
C = [[sum(math.dist(p, s) < 150 for s in spawns) for p in P] for spawns in S]
for k, p in enumerate(P):
    print('%5d %6d' % p, *[c[k] for c in C])
for c in C:
    print('points with fewer than 3 enemies: %d of %d, median %d' % (sum(n < 3 for n in c), len(c), sorted(c)[len(c) // 2]))
