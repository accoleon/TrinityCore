"""The same in the logs.   uv run --with click trail_logs.py"""
import importlib.util, importlib.machinery, sys, collections as C, math, glob, os
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); tot = C.Counter(); B = C.Counter(); n = 0
for run in sys.argv[1].split(','):
    try: r = mc.resolve_ref(run, cache); act, ab = r.master(); P = r.positions(); pl = r.players()
    except mc.Fail: continue
    tk = [m for m, v in pl.items() if v['role'] == 'tank'][0]; n += 1; S = C.Counter()
    for u, v in P.items():
        a = act.get(int(u.split('.')[0]), {})
        if a.get('type') != 'NPC' or a.get('petOwner'): continue
        last = -9
        for q in v:
            if q[0] > 420: break
            if q[0] - last < 1: continue
            last = q[0]; m = r.near(f'{tk}.0', q[0], 0.6)
            if not m: continue
            d = math.dist(m[1:3], q[1:3]); S['n'] += 1
            for L in (30, 40, 60, 80): S[L] += d > L
            if d > 40: B[a['name']] += 1
    print(run, S['n'], {L: round(100 * S[L] / max(S['n'], 1), 1) for L in (30, 40, 60, 80)}); tot.update(S)
print('all', n, tot['n'], {L: round(100 * tot[L] / tot['n'], 1) for L in (30, 40, 60, 80)}, B.most_common(6))
