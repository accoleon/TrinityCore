"""paired.py SEEDS BEFORE AFTER: two rotation files on the same fights, losses and seeds. One fight's mean over its seeds is one observation, 95% interval by drawing fights again.
half 0: the parties the rows were chosen on, half 1: held out"""
import sys, os, collections, random, pickle; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dev
if __name__ == '__main__':
    n = int(sys.argv[1]); A, B = sys.argv[2:4]; K = ['trash', 'trash200', 'trash300', 'trash400', 'boss', 'boss115']; D = dev.table([A, B], K, n, show=False); rnd = random.Random(1); pickle.dump({k: [(x['id'], x['t'], x['dmg'], x['eff'], x['died'], x['mx']) for x in v] for k, v in D.items()}, open(dev.TMP + '/paired.pkl', 'wb'))
    print(f'{n} seeds, {os.path.basename(A)} > {os.path.basename(B)}')
    for k in K:
        for h in (0, 1, None):
            f = collections.defaultdict(lambda: [[], []])
            for i, F in enumerate((A, B)):
                for x in D[F, k, '']:
                    if h is None or x['h'] == h: f[x['id']][i].append(x)
            row = []
            for name, g in (('a member dies %', lambda x: 100 * x['died']), ('healer or dealer first %', lambda x: 100 * (x['who'] in ('h', 'd'))), ('healing k/s', lambda x: x['eff'] / x['t'] / 1e3), ('time under 60% %', lambda x: 100 * x['low'] / x['t']), ('damage k/s', lambda x: x['dmg'] / x['t'] / 1e3)):
                a = [sum(map(g, v[0])) / len(v[0]) for v in f.values()]; b = [sum(map(g, v[1])) / len(v[1]) for v in f.values()]; d = [y - x for x, y in zip(a, b)]; m = len(d)
                q = sorted(sum(rnd.choice(d) for _ in d) / m for _ in range(2000)); row.append(f'{name} {sum(a) / m:.1f} > {sum(b) / m:.1f} ({sum(d) / m:+.1f} [{q[50]:+.1f}, {q[1950]:+.1f}])')
            print(f"{k:9s} {'chosen on' if h == 0 else 'held out' if h == 1 else 'all':9s} {len(f):4d} fights | " + ' | '.join(row), flush=True)
