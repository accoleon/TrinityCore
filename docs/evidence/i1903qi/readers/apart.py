#!/usr/bin/env python3
"""apart.py DB:RUN ... - auras that stand 2.5 s or longer: who walks, the bearer or the neighbour, and where both stand relative to the healer.
apart.py LOGS.json - the same from the logs' positions."""
import sys, json, collections, statistics as st
from surge import logs, ours, D
import sqlite3
med = lambda v: st.median(v) if v else float('nan')
def show(name, S):
    print(f'{name}: auras {len(S)}')
    for lab, sel in (('all', S),):
        for s in (0, 1, 2, 3, 4, 6, 8):
            v = [x for x in sel if s in x['n']]
            if v: print(f"   age {s} s: n {len(v):3d} neighbours in 4 yd {st.mean(x['n'][s] for x in v):.2f}  bearer walked {med([x['b'][s] for x in v]):5.1f} yd  those near at the start walked {med([y for x in v for y in x['w'][s]]):5.1f} yd  nearest other member {med([x['m'][s] for x in v]):5.1f} yd")
def calc(pos, members, b, a, e):
    x = dict(n={}, b={}, w={}, m={}); p0 = pos(b, a)
    if not p0: return None
    near = [m for m in members if m != b and pos(m, a) and dist(pos(m, a), p0) <= 5]
    for s in (0, 1, 2, 3, 4, 6, 8):
        if a+s > e+.1: break
        p = pos(b, a+s); o = [(m, pos(m, a+s)) for m in members if m != b]
        o = [(m, q) for m, q in o if q]
        if not p or not o: continue
        x['n'][s] = sum(dist(p, q) <= 4.5 for m, q in o); x['m'][s] = min(dist(p, q) for m, q in o); x['b'][s] = dist(p, p0)
        x['w'][s] = [dist(q, pos(m, a)) for m, q in o if m in near]
    return x
dist = lambda a, b: ((a[0]-b[0])**2+(a[1]-b[1])**2)**.5
if __name__ == '__main__':
    for a in sys.argv[1:]:
        if a.endswith('.json'):
            S = []
            raw = json.load(open(a))
            for k in logs(a):
                r = raw[k['name'][4:]]; P = D(list)
                for e in r['taken']+r['casts']:
                    who = e['targetID'] if e.get('resourceActor') == 2 else e['sourceID'] if e.get('resourceActor') == 1 else None
                    if who is not None and 'x' in e: P[who].append(((e['timestamp']-r['t0'])/1000, e['x']/100, e['y']/100))
                for v in P.values(): v.sort()
                mem = {h[1] for h in k['hits']}
                def pos(m, t):
                    q = min(P[m], key=lambda z: abs(z[0]-t), default=None); return q[1:] if q and abs(q[0]-t) < 1.0 else None
                S += [y for x in k['auras'] if x[1]-x[0] >= 2.5 for y in [calc(pos, mem, x[2], x[0], x[1])] if y]
            show('logs', S)
        else:
            p, run = a.split(':'); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True); S = []
            for (i, s, ks), k in zip(c.execute('select instance_id,started_ms,id from keystone_run where run_id=? order by id', (run,)).fetchall(), ours(a)):
                mem = [g for g, in c.execute('select guid from keystone_member where keystone_run=?', (ks,))]
                def pos(m, t):
                    t = s+t*1000; q = c.execute('select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1', (run, m, t-600, t+600, t)).fetchone(); return q and (q[0]/100, q[1]/100)
                S += [y for x in k['auras'] if x[1]-x[0] >= 2.5 for y in [calc(pos, mem, x[2], x[0], x[1])] if y]
            show(a.split('/')[-1], S)
