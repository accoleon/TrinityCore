"""ridge.py: the chance of packs 25 to 28 and of 32 with 33 as one gather, for each party of i1903no: the base, the tree, and the tree with The Winter Squall's row of the recordings."""
import choose as K, replay as R
F = R.load('no', 'nb', 'mj'); R.health(F); old = R.SEED[250478]; best = {}
for f in F:
    if f['src'] != 'no' or f['o'].get('free') or f['spec'] != 'Blood': continue
    k = f['level'], f['group'][-1]
    if 1000 <= f['at'] and k not in best: best[k] = f
for k, f in sorted(best.items()):
    out = []
    for ns in ((25, 26, 27, 28), (25, 26, 27), (32, 33)):
        U = [(f'{n}.{i}', p) for n in ns for i, p in enumerate(K.packs('keystone/blood', n))]; r = []
        for L, row in ((K.base, old), (K.tree, old), (K.tree, (old[0], 235e3, old[2]))): R.SEED[250478] = row; r.append(K.chance(L, f, U, [])[0])
        R.SEED[250478] = old; out.append(f"{ns[0]}-{ns[-1]} ({sum(len(p) for _, p in U)}): " + ' '.join(f'{x:.2f}' for x in r))
    print('+%d %s' % k, '|', ' | '.join(out))
