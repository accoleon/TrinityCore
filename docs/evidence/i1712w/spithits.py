#!/usr/bin/env python3
"""Corrosive Spit per cast: its target, whether the line hit the target, and how many players it hit (Server.log lines).
usage: spithits.py SERVERLOG [SERVERLOG...]"""
import sys, re, collections
rc = re.compile(r'\[3421 t=([0-9.]+)s i(\d+)\] Spawn of Vexhul \(\d+\) casts 1291478 Corrosive Spit on (\S+)')
rh = re.compile(r'\[3421 t=([0-9.]+)s i(\d+)\] Spawn of Vexhul \(\d+\) casts 1293295 Corrosive Spit on (\S+)')
rd = re.compile(r'\[3421 t=([0-9.]+)s i(\d+)\] Spawn of Vexhul \(\d+\) dies')
tot = collections.Counter()
for f in sys.argv[1:]:
    casts, hits, deaths = [], collections.defaultdict(list), collections.defaultdict(list)
    for l in open(f, errors='replace'):
        m = rc.search(l)
        if m: casts.append((m.group(2), float(m.group(1)), m.group(3)))
        m = rh.search(l)
        if m: hits[m.group(2)].append((float(m.group(1)), m.group(3)))
        m = rd.search(l)
        if m: deaths[m.group(2)].append(float(m.group(1)))
    for inst, t, who in casts:
        land = t + 5.0
        near = [w for (th, w) in hits[inst] if abs(th - land) < 0.25]
        hit = who in near
        tot['casts'] += 1; tot['target_hit'] += hit; tot['hits'] += len(near)
        print('%s i%s %6.1f %-14s target %s  players hit at %.1f: %d' % (f.split('/')[-1], inst, t, who, 'HIT ' if hit else 'miss', land, len(near)))
print(dict(tot))
