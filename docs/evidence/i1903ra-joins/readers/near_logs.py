"""How near logged members come to creatures that stand at their spawn before those fight, and whether the creature then began to fight.
uv run --with click near_logs.py SPAWNS.tsv [UNTIL]"""
import importlib.util, importlib.machinery, sys, collections as C, math, glob, os, statistics as S
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
SP = [r.rstrip('\n').split('\t') for r in open(sys.argv[1])]; until = float(sys.argv[2]) if len(sys.argv) > 2 else 420
SP = [(int(g), int(e), -float(y), float(x), int(m)) for g, e, x, y, z, m, w in SP]
NAME = {}; cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); T = C.defaultdict(list); wake = []; spirits = []; n = 0
for p in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json')):
    run = os.path.basename(p)[:-5]
    try: r = mc.resolve_ref(run, cache); act, ab = r.master(); pl = r.players()
    except mc.Fail: continue
    P = r.positions()
    if len(P) < 50: continue
    n += 1; first = {}
    for ty, side in (('DamageDone', 'Friendlies'), ('DamageTaken', 'Friendlies'), ('Casts', 'Enemies')):
        for e in r.events(ty, side, check=False):
            for w in ('source', 'target'):
                u = (e.get(w + 'ID'), e.get(w + 'Instance', 0)); a = act.get(u[0], {})
                if a.get('type') == 'NPC' and not a.get('petOwner'):
                    t = r.fs(e['timestamp']); first[u] = min(first.get(u, 1e9), t)
    for u, t0 in sorted(first.items(), key=lambda q: q[1]):
        a = act[u[0]]; q = P.get(f'{u[0]}.{u[1]}')
        if a.get('gameID') == 245855 and t0 < until: spirits.append((run, round(t0), sum(abs(t0 - t) < 6 for v, t in first.items() if v != u)))
        if t0 > until or not q or q[0][0] - t0 > 0.6: continue
        home = [x for x in SP if x[1] == a.get('gameID') and x[4] == 0 and math.dist(x[2:4], q[0][1:3]) < 1.0]
        if not home: continue
        for m, v in pl.items():
            ds = [(math.dist(x[1:3], home[0][2:4]), x[0]) for x in P.get(f'{m}.0', []) if x[0] < t0 - 3]
            if ds:
                d, t = min(ds); T[v['role']].append(d)
                # within 16 yd for 3 s before it fought: did it notice?
                if d < 16: wake.append((run, a['name'], round(t), round(t0), v['role'], round(d, 1)))
print('logs', n)
for role, v in T.items(): v.sort(); print(role, 'pairs', len(v), 'under 16 yd', sum(x < 16 for x in v), '16-18', sum(16 <= x < 18 for x in v), '18-20', sum(18 <= x < 20 for x in v), '20-25', sum(20 <= x < 25 for x in v))
print('nearer than 16 yd more than 3 s before the creature fought', len(wake)); print('\n'.join(map(str, wake[:40])))
B = C.defaultdict(list)
for run, t, k in spirits: B[run].append((t, k))
print('Spirits of Hunger: first touch and how many other creatures began within 6 s'); print('\n'.join(f'{a} {b}' for a, b in B.items()))
