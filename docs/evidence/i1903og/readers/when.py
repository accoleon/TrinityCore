"""Distances round each landing of a prison, by the second before or after it: when.py log PKL | when.py ours DB RUN.
A logged member's place is that of its cast nearest to the time (within 1.5 s); ours is the 1 s sample."""
import sys, math, bisect, pickle, sqlite3, collections as C, statistics as S
RANGED = {262: 1, 62: 1, 63: 1, 64: 1, 102: 1, 258: 1, 265: 1, 266: 1, 267: 1, 253: 1, 254: 1, 1467: 1, 1473: 1}
def role(ro, spec):
    if ro == 'tank': return 'tank'
    if ro == 'healer': return 'healer'
    if isinstance(spec, int): return 'ranged' if spec in RANGED else 'melee'
    return 'ranged' if any(k in spec for k in ('Elemental', 'Mage', 'Balance', 'Shadow', 'Warlock', 'BeastMastery', 'Marksmanship', 'Devastation', 'Augmentation')) else 'melee'
waves = []  # (place function by member, roles, landing)
def nearest(v, ts, t, lim):
    i = bisect.bisect_left(ts, t); c = [j for j in (i - 1, i) if 0 <= j < len(v)]
    if not c: return None
    j = min(c, key=lambda j: abs(ts[j] - t))
    return v[j][1:] if abs(ts[j] - t) <= lim else None
if sys.argv[1] == 'log':
    D = pickle.load(open(sys.argv[2], 'rb')); L = pickle.load(open(sys.argv[2].replace('casts', 'dmg'), 'rb'))
    for r, k in D.items():
        if L.get(r, {}).get('level', 0) < 18: continue
        P = {g: sorted((c[0], c[5] / 100, c[6] / 100) for c in k['casts'] if c[1] == g and c[5] is not None) for g in k['pl']}
        T = {g: [x[0] for x in v] for g, v in P.items()}
        for i, w in enumerate(k['land']):
            waves.append((lambda g, t, P=P, T=T: nearest(P[g], T[g], t, 1.5), {g: role(p[1], p[0]) for g, p in k['pl'].items()}, w))
else:
    d = sqlite3.connect(f'file:{sys.argv[2]}?mode=ro', uri=True); run = int(sys.argv[3])
    for ki, inst in d.execute('select id,instance_id from keystone_run where run_id=?', (run,)).fetchall():
        R = {g: role(ro, s) for g, ro, s in d.execute('select guid,role,spec from keystone_member where keystone_run=?', (ki,))}
        P = {g: [(t / 1000, x / 100, y / 100) for t, x, y in d.execute('select t,x,y from member_sample where run_id=? and instance_id=? and guid=? order by t', (run, inst, g))] for g in R}
        T = {g: [x[0] for x in v] for g, v in P.items()}; last = 0
        for b, in d.execute('select c.begin_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 order by 1', (run, inst)):
            if b - last > 6000: waves.append((lambda g, t, P=P, T=T: nearest(P[g], T[g], t, 1.1), R, b / 1000)); last = b
print(sys.argv[1], 'waves', len(waves)); print(' sec | pair median, widest (all five placed) n | yards to the tank: healer, ranged, melee | ranged to the healer')
for s in range(-14, 17):
    pm, pw, to = [], [], C.defaultdict(list)
    for at, R, w in waves:
        P = {g: at(g, w + s) for g in R}; tk = next((P[g] for g in R if R[g] == 'tank'), None); he = next((P[g] for g in R if R[g] == 'healer'), None)
        Q = [p for p in P.values() if p]
        if len(Q) == 5:
            q = [math.dist(a, b) for i, a in enumerate(Q) for b in Q[:i]]; pm.append(S.median(q)); pw.append(max(q))
        for g in R:
            if P[g] and tk and R[g] != 'tank': to[R[g]].append(math.dist(P[g], tk))
            if P[g] and he and R[g] == 'ranged': to['rh'].append(math.dist(P[g], he))
    f = lambda k: '%5.1f(%5.1f)' % (S.median(to[k]), S.quantiles(to[k], n=10)[7]) if len(to[k]) > 3 else '   -'
    print('%4d | %5.1f %5.1f n%-3d | %s %s %s | %s' % (s, S.median(pm) if pm else 0, S.median(pw) if pw else 0, len(pm), f('healer'), f('ranged'), f('melee'), f('rh')))
