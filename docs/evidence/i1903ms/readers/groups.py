"""groups.py: per specialization of the tank and key: the gathers with a death each projection refuses, the calls that were right and the expected deaths, over the constant of the others' deaths; the tree's library alone after the base's line."""
import collections as C, replay as R, route as T
base, tree = R.libs(); F = [f for f in R.F if R.judged(f) and f['src'] != 'ref']
def line(name, L, new):
    R.rows(new); c = C.Counter()
    for f in F:
        p = R.seen(L, f)[0]; r = p > R.limit(f); d = R.died(f)
        for k in ((f['spec'], f['level']), 'mj' if f['src'] == 'mj' else 'older'): c[k, 'n'] += 1; c[k, 'd'] += d; c[k, 'r'] += r and d; c[k, 'ok'] += r == d; c[k, 'e'] += p
    print(name, '|', ' | '.join(f"{k if isinstance(k, str) else k[0][:5] + ' +' + str(k[1])}: refused {c[k, 'r']} of {c[k, 'd']}, right {c[k, 'ok']} of {c[k, 'n']}, expected {c[k, 'e']:.1f}" for k in (('Blood', 20), ('Blood', 24), ('Brewmaster', 20), ('Brewmaster', 24), 'mj', 'older')))
line('base 12', base, False)
for o in (12, 13, 14, 15, 16, 18):
    tree.constants.argtypes = [R.D, R.D]; tree.constants(1.6, o); line(f'tree {o}', tree, True)
    g = T.gathers[0]; print('   first gather at +24, pulls 1 to 2, 3, 4:', ' '.join('%.2f' % T.chance([c for c in g if c[2] <= n], 24, True, 1.0)[0] for n in (2, 3, 4)))
