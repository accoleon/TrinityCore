#!/usr/bin/env python3
"""reach.py SPAWNS.tsv SET.sqlite : creatures of the dungeon by the distance of their spawn point to the nearest player, each 5 s of the first 250 s of every key.
A creature that fought is left out from its fight on. SPAWNS: guid, entry, x, y, z, MovementType, formation leader."""
import sqlite3, sys, bisect, collections, statistics as st
S = [l.split('\t') for l in open(sys.argv[1]).read().splitlines()[1:]]
S = [(int(a[0]), int(a[1]), *map(float, a[2:5]), int(a[5])) for a in S]
db = sqlite3.connect(sys.argv[2]); scale = float(sys.argv[3]) if len(sys.argv) > 3 else 1
B = [40, 60, 80, 100, 130, 170, 1e9]; T = collections.Counter(); H = collections.Counter(); n = 0; total = 0; walk = collections.Counter()
for inst, s in db.execute('select instance_id, started_ms from keystone_run').fetchall():
    gone = {}
    for b, x, y, z, e in db.execute('select c.begin_ms,c.begin_x,c.begin_y,c.begin_z,u.entry from creature_combat c join unit u on u.id=c.unit where c.instance_id=? order by 1', (inst,)):
        c = [((q[2]-x)**2+(q[3]-y)**2, q[0]) for q in S if q[1] == e and q[0] not in gone]
        if c: gone[min(c)[1]] = b
    P = collections.defaultdict(dict)
    for t, g, x, y, z in db.execute('select t,guid,x,y,z from member_sample where instance_id=? and t between ? and ?', (inst, s, s+250000)):
        P[(t-s)//5000][g] = (x/scale, y/scale, z/scale)
    for k, p in P.items():
        n += 1
        for q in S:
            if gone.get(q[0], 1 << 60) < s + k*5000: continue
            near = min(p.values(), key=lambda a: (a[0]-q[2])**2+(a[1]-q[3])**2+(a[2]-q[4])**2)
            d = ((near[0]-q[2])**2+(near[1]-q[3])**2+(near[2]-q[4])**2)**.5
            total += 1; T[bisect.bisect_left(B, d)] += 1
            if q[5] == 2: walk[d > 80] += 1
            if d <= 80:
                for h in (10, 15, 20, 30): H[h] += abs(near[2]-q[4]) > h
print(f'{n} samples, {total/n:.1f} living creatures that have not fought a sample'); c = 0
for i, b in enumerate(B): c += T[i]; print(f'within {b if b < 1e9 else "any":>4} yd {c/n:7.1f}  {100*c/total:5.1f} %')
print('of those within 80 yd, further above or below the nearest player than', {h: f'{v/n:.1f}' for h, v in H.items()}, 'yd; waypoint walkers within/beyond 80:', walk[False]/n, walk[True]/n)
