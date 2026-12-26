#!/usr/bin/env python3
"""reach.py LOGS.json DB:RUN ... - how far from the bearer a neighbour stands as the circle hits it, and members inside that were not hit."""
import sys, json, sqlite3, statistics as st
from surge import logs, ours, D
def out(n, v):
    v.sort(); print(n, 'neighbour hits', len(v), 'median %.1f' % st.median(v), 'p90 %.1f' % v[int(.9*len(v))], 'max', [round(x, 1) for x in v[-6:]], 'over 4.5 yd %.0f%%' % (100*sum(x > 4.5 for x in v)/len(v)), 'over 5.6 yd %.0f%%' % (100*sum(x > 5.6 for x in v)/len(v)))
v = []; raw = json.load(open(sys.argv[1]))
for k in logs(sys.argv[1]):
    r = raw[k['name'][4:]]; at = D(list)
    for e in r['taken']+r['casts']:
        who = e['targetID'] if e.get('resourceActor') == 2 else e['sourceID'] if e.get('resourceActor') == 1 else None
        if who is not None and 'x' in e: at[who].append(((e['timestamp']-r['t0'])/1000, e['x']/100, e['y']/100))
    def pos(m, t):
        q = min(at[m], key=lambda z: abs(z[0]-t), default=None); return q[1:] if q and abs(q[0]-t) < .15 else None
    for h in k['hits']:
        for a in k['auras']:
            if a[3] == h[2] and a[2] != h[1] and a[0]-.1 <= h[0] <= a[1]+.1:
                p, q = pos(h[1], h[0]), pos(a[2], h[0])
                if p and q: v.append(((p[0]-q[0])**2+(p[1]-q[1])**2)**.5)
out('logs', v); v = []
for arg in sys.argv[2:]:
    p, run = arg.split(':'); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    for (i, s), k in zip(c.execute('select instance_id,started_ms from keystone_run where run_id=? order by id', (run,)).fetchall(), ours(arg)):
        L = c.execute('select t,guid,source,x,y from damage_taken where run_id=? and instance_id=? and spell=1239871', (run, i)).fetchall()
        for t, g, src, x, y in L:
            for a in k['auras']:
                if a[3] == src and a[2] != g and a[0]-.1 <= (t-s)/1000 <= a[1]+.1:
                    q = next((z for z in L if z[1] == a[2] and z[2] == src and abs(z[0]-t) < 60), None)
                    if q: v.append((((x-q[3])**2+(y-q[4])**2)**.5)/100)
out('ours', v)
