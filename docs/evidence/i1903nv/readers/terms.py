"""terms.py: what the chance is made of (the sum over a gather's seconds of the mean square of a member's loss beyond its healing, of its health), projected against recorded, by key level and creatures; per set."""
import collections as C, math, replay as R
base, tree = R.lib('base', '88ea960363c'), R.lib('tree'); ALL = R.load('no', 'nb', 'mj'); R.health(ALL); SETS = {'nb+mj': ('nb', 'mj'), 'no': ('no',)}
by = lambda f: f['d']['other_reach'] * {20: .50, 24: .62}[f['level']] / .65
print('tank, level, creatures | gathers | tank: recorded, base, tree | others: recorded, base, tree | kill seconds recorded, projected')
for name, S in SETS.items():
    G = C.defaultdict(list)
    for f in ALL:
        if f['src'] not in S or not R.judged(f): continue
        for L in (base, tree): L.constants(1, 1, 1, 1e9)
        o = R.project(base, f)[1]; q = R.project(tree, f, other_reach=by(f))[1]; mt, mo, _ = R.measured(f); G[f['spec'][:5], f['level'], R.band(R.size(f))].append((mt, o[0], q[0], mo, o[1], q[1], f['o']['fight_s'], o[2], f['o']['outcome'] == 'kill' and o[2] > 0))
    err = [0] * 4
    for k, v in sorted(G.items(), key=str):
        s = [sum(x[i] for x in v) for i in range(6)]; K = [x for x in v if x[8]]
        print(name, *k, '|', len(v), '| %.3f %.3f %.3f | %.3f %.3f %.3f' % tuple(s), '| %.0f %.0f' % tuple(sum(x[i] for x in K) / max(1, len(K)) for i in (6, 7)))
    for i, (a, b) in enumerate(((0, 1), (0, 2), (3, 4), (3, 5))):
        r = [(len(v), math.log(sum(x[b] for x in v) / sum(x[a] for x in v))) for k, v in G.items() if k[0] == 'Blood']; m = sum(n * x for n, x in r) / sum(n for n, _ in r); err[i] = (math.exp(m), math.sqrt(sum(n * (x - m) ** 2 for n, x in r) / sum(n for n, _ in r)))
    print(name, 'Blood: mean ratio and its scatter over the bands (log) | tank base %.2f %.2f, tree %.2f %.2f | others base %.2f %.2f, tree %.2f %.2f' % sum(err, ()))
