"""Do the procs that choose targets by themselves strike creatures that nobody has pulled? Creatures standing at a home several logs share, and
the strikes whose centre lay within reach of that home before the creature was touched.   uv run --with click proc_spares.py RUN,RUN|all"""
import importlib.util, importlib.machinery, sys, collections as C, math, glob, os
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
runs = [os.path.basename(p)[:-5] for p in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json'))] if sys.argv[1] == 'all' else sys.argv[1].split(',')
SP = C.defaultdict(list)
for q in open(os.path.dirname(os.path.abspath(sys.argv[2]))+'/spawns.tsv'):
    f = q.split('\t'); SP[int(f[1])].append((float(f[2]), float(f[3]), float(f[4]), int(f[5])))
ASK = {1310209: 'Void Eruption', 1310088: 'Acidbrood Scourge', 1306639: 'Venomfang Burst', 432616: 'Sacred Weapon', 459497: 'Nimble Flurry'}
R = 10.0; data = {}; homes = C.defaultdict(list)
for run in runs:
    try:
        r = mc.resolve_ref(run, cache); act, ab = r.master(); D = r.events('DamageDone', 'Friendlies', check=False); T = r.events('DamageTaken', 'Friendlies', check=False); K = r.events('Casts', 'Enemies', check=False)
    except mc.Fail as e: print('skip', run, str(e)[:90]); continue
    if len(D) < 5000: print('skip', run, len(D)); continue
    P = r.positions(); first = {}
    for ev in (D, T, K):
        for e in ev:
            for w in ('source', 'target'):
                u = (e.get(w + 'ID'), e.get(w + 'Instance', 0))
                if act.get(u[0], {}).get('type') != 'NPC' or act[u[0]].get('petOwner'): continue
                t = r.fs(e['timestamp'])
                if u not in first or t < first[u][0]: first[u] = (t, e.get('abilityGameID') if ev is D else None)
    H = {}
    for u, (t, a) in first.items():
        p = P.get(f'{u[0]}.{u[1]}')
        if p and p[0][0] - t < 0.6: H[u] = (p[0][1], p[0][2], t, a); homes[act[u[0]].get('gameID')].append((run, p[0][1], p[0][2]))
    data[run] = (r, act, D, P, H)
print('logs', len(data))
S = []; Z = C.defaultdict(list); BY = C.Counter(); tot = C.defaultdict(C.Counter); L = []
for run, (r, act, D, P, H) in data.items():
    still = {}
    for u, (x, y, t, a) in H.items():
        same = {q[0] for q in homes[act[u[0]].get('gameID')] if math.dist(q[1:], (x, y)) < 1.0}
        e_ = act[u[0]].get('gameID'); sp = [q for q in SP.get(e_, []) if math.dist(q[:2], (y, -x)) < 2.5 and q[3] == 0]
        if len(same) >= 3 and sp: still[u] = (x, y, t, a)
    G = C.defaultdict(dict)
    for e in D:
        if e['type'] == 'damage' and e.get('abilityGameID') in ASK and 'x' in e and e.get('resourceActor') == 2: G[(e['timestamp'], e['sourceID'], e['abilityGameID'])][(e['targetID'], e.get('targetInstance', 0))] = (e['x'] / 100, e['y'] / 100)
    for (ts, src, a), hit in G.items():
        t = r.fs(ts); pts = list(hit.values()); cand = [c for c in pts if all(math.dist(c, q) <= R + 3 for q in pts)]
        if not cand: continue
        for u, (x, y, T0, by) in H.items():
            if t < T0 + 1: continue
            p = r.near(f'{u[0]}.{u[1]}', t, 0.35)
            if not p or not p[4]: continue
            cs = [c for v, c in hit.items() if v != u and c in cand]
            if not cs: continue
            d = max(math.dist(c, p[1:3]) for c in cs)
            if d <= 6: tot[ASK[a]]['in the fight within 6: ' + ('struck' if u in hit else 'not struck')] += 1
        for u, (x, y, T0, by) in still.items():
            if t > T0 + 0.005: continue
            struck = u in hit
            oth = [c for v, c in hit.items() if v != u] 
            cs = [c for c in cand if c != (x, y)] or ([] if struck else cand)
            if not cs: tot[ASK[a]]['alone'] += struck; continue
            d = max(math.dist(c, (x, y)) for c in cs)
            if struck and T0 - t < 0.01:
                tot[ASK[a]]['struck, untouched before'] += 1; L.append((run, round(t, 1), ASK[a], act[u[0]]['name'], u[1], round(min(math.dist(c, (x, y)) for c in cs), 1)))
            elif not struck and T0 - t > 1.0:
                for lim in (6, 8, 10):
                    if d <= lim: tot[ASK[a]][f'spared within {lim}'] += 1
                if d <= 11 and act[u[0]]['name'] != 'Snow Orb Stalker': S.append((ASK[a], run, round(t, 1), act[u[0]]['name'], u[1], round(d, 1), len(hit), round(T0 - t, 1)))
                if d <= 6: Z[(ASK[a], run, u)].append(round(T0 - t, 1)); BY[(ASK[a], act[u[0]]['name'])] += 1
    print(run, 'creatures', len(H), 'standing at a shared home', len(still))
for a, q in tot.items(): print(a, dict(q))
print('distinct creatures spared within 6 yd', C.Counter(k[0] for k in Z)); print('by creature', BY.most_common(14)); print('seconds before first touch, median', {a: sorted(x for k, v in Z.items() if k[0] == a for x in v)[len([x for k, v in Z.items() if k[0] == a for x in v]) // 2] for a in {k[0] for k in Z}}); print('\n'.join(map(str, L)))

print('SPARED')
for q in sorted(S): print(q)
