#!/usr/bin/env python3
"""modes.py Server.log SET.sqlite SERVER_START_MS : the counting build, where instance id modulo 3 selects the rule: 0 every update, 1 the distance only, 2 the distance and the idle period.
Processor time of InstanceMap::Update by rule over the first 250 s of the keys, the counts of a visited update, and the walkers' positions against rule 0 at the same second of the key."""
import collections, math, sqlite3, statistics as st, sys, re
start = {i: s - int(sys.argv[3]) for i, s in sqlite3.connect(sys.argv[2]).execute('select instance_id, started_ms from keystone_run')}  # the log has milliseconds since the server started: argument 3
cpu = collections.defaultdict(list); walk = {}; count = None
for l in open(sys.argv[1], errors='replace'):
    if 'MAPCPU' in l: i, t, ns, n = map(int, l.split('MAPCPU ')[1].split()); cpu[i].append((t, ns, n))
    elif 'VISITCOUNT' in l: count = list(map(int, l.split('VISITCOUNT')[1].split()))
    elif 'WALKERS' in l:
        a = l.split('WALKERS ')[1].split(); i, t = int(a[0]), int(a[1])
        if i in start:
            for w in a[2:]: g, x, y, z = w.split(':'); walk[i, round((t-start[i])/1000), int(g)] = (float(x), float(y), float(z))
R = collections.defaultdict(list)
for i, s in start.items():
    c = [x for x in cpu[i] if s <= x[0] <= s+250000]
    if len(c) > 2: R[i % 3].append(((c[-1][1]-c[0][1])/1e6/((c[-1][0]-c[0][0])/1000), (c[-1][1]-c[0][1])/1e3/(c[-1][2]-c[0][2])))
for m in sorted(R): print(f"rule {m}: {len(R[m])} keys, {st.mean(a for a,_ in R[m]):.1f} ms of processor time a second of play (each {' '.join(f'{a:.0f}' for a,_ in sorted(R[m]))}), {st.mean(b for _,b in R[m]):.0f} us an update")
N = 'UPDATES CREATURES 40 60 80 100 130 170 FAR COMBAT MOVING WAYPOINT AURA DEAD SUMMON SCRIPT NEAR_OWNREASON FAR_EVERY FAR_FORMATION FAR_DUE FAR_HELD IDLE_NEAR GO GO_40 GO_80 GO_FURTHER GO_UPDATED LOSFREE80 LOSCHECK Z15'.split()
if count: print('a visited update:', ', '.join(f'{n} {v/count[0]:.1f}' for n, v in zip(N[1:], count[1:])))
by = collections.defaultdict(lambda: collections.defaultdict(list))
for (i, t, g), p in walk.items():
    if 0 <= t <= 250: by[g, t][i % 3].append(p)
D = collections.defaultdict(list)
for k, m in by.items():
    for r in list(m):
        for n, p in enumerate(m[r]):
            for q in (m[0][n+1:] if r == 0 else m.get(0, [])): D[r].append(math.dist(p, q))
for r in sorted(D): d = sorted(D[r]); print(f'walkers, rule {r} against rule 0: {len(d)} pairs at the same second of the key, distance median {d[len(d)//2]:.1f} yd, 90 % {d[int(.9*len(d))]:.1f}, largest {d[-1]:.1f}')
