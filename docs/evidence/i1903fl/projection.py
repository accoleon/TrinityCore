"""The whole key at +24, key start to Nalorakk's death, from drawn parts; the time limit is 1921 s.

usage: python3 projection.py [--samples N]

Drawn (triangular: least, most likely, most): what this branch did not simulate. The fights with trash after The Hoardmonger come from second_sim.py on one
draw of the party's learned values, which also sets Nanea's fight. The least and most values are the ends of ranges earlier runs give or, marked *, an
assumption. No death, no wipe. The chance is a share of the draws: it holds only if the inputs do."""
import random, statistics as st, sys
import second_sim as S
LIMIT = 1921
T = {'before The Hoardmonger is pulled': (540, 640, 865),        # i1903ff's projection
     'The Hoardmonger': (225, 237, 296),                         # *the +24 reference 237 s, its band reaches +25%; the lower end is assumed
     'walk to route pull 16': (12, 20, 24),                       # waits.txt
     'Winter to Sentinel of Winter': (20, 28, 67),                # i1903eo expects 25-30, the +2 parties' median is 67
     'Sentinel of Winter': (184, 223, 280),                       # i1903eo's own rate, the reference, reference + 25%
     'Sentinel to route pull 23': (26, 31, 41),                   # waits.txt
     'last pack to Nanea': (15, 20, 40),                          # i1903eo expects 15; the +2 parties with every pack up need 34-40
     'Nanea to Nalorakk': (25, 28, 39),                           # waits.txt
     'Nalorakk': (188, 222, 278)}                                 # as Sentinel
ORDER = ['before The Hoardmonger is pulled', 'The Hoardmonger', 'walk to route pull 16', 'route pulls 16 to 21/22', 'Winter to Sentinel of Winter', 'Sentinel of Winter', 'Sentinel to route pull 23', 'route pulls 23 to 27',
         'last pack to Nanea', 'Nanea', 'Nanea to Nalorakk', 'Nalorakk']


def run(n, new, fix={}, exp=None):
    rnd = random.Random(1903); dec = S.DEC; out = []
    for _ in range(n):
        m = {k: rnd.choice(v) * (1e3 if k in ('d1', 'cap') else 1) for k, v in dec.items()}
        if exp: m['a'] = exp
        p = {k: rnd.triangular(a, c, b) for k, (a, b, c) in T.items()}
        s = lambda pulls, at, wind: S.play(m, pulls, at, new, new, new, wind)[0]
        p['route pulls 16 to 21/22'] = s(range(16, 22 if new else 23), (4242, -5284), 19); p['route pulls 23 to 27'] = s(range(23, 28), (4528, -4906), None)
        p['Nanea'] = 65.27e6 / m['d1']; p.update(fix); out.append(p)
    return out


if __name__ == '__main__':
    n = int(sys.argv[sys.argv.index('--samples') + 1]) if '--samples' in sys.argv else 300; q = lambda v, x: sorted(v)[int(x * (len(v) - 1))]
    old, new = run(n, 0), run(n, 1); key = lambda R: [sum(p.values()) for p in R]
    print('| part | merged tree: median (10-90%) | this branch: median (10-90%) | width | share of the variance |\n|---|---|---|---|---|')
    var = st.variance(key(new))
    for k in ORDER:
        a, b = [p[k] for p in old], [p[k] for p in new]; tot = key(new); mt = st.mean(tot); mb = st.mean(b)
        cov = sum((x - mb) * (y - mt) for x, y in zip(b, tot)) / (n - 1)
        print(f'| {k} | {q(a, .5):.0f} ({q(a, .1):.0f}-{q(a, .9):.0f}) | {q(b, .5):.0f} ({q(b, .1):.0f}-{q(b, .9):.0f}) | {q(b, .9) - q(b, .1):.0f} | {100 * cov / var:.0f}% |')
    for name, R in (('merged tree', old), ('this branch', new)):
        k = key(R); d = [sum(p[x] for x in ORDER[:2]) for p in R]; after = [x - y for x, y in zip(k, d)]
        print(f'\n{name}: key {q(k, .5):.0f} s ({q(k, .1):.0f}-{q(k, .9):.0f}); The Hoardmonger dead at {q(d, .5):.0f} ({q(d, .1):.0f}-{q(d, .9):.0f}), after it {q(after, .5):.0f} ({q(after, .1):.0f}-{q(after, .9):.0f})')
        print('  in time without a death: %.0f%%; with 1, 2, 3, 4 deaths at 35 s each: %s; at 105 s each: %s' % (100 * sum(x <= LIMIT for x in k) / n, *(', '.join(f'{100 * sum(x + c * j <= LIMIT for x in k) / n:.0f}%' for j in (1, 2, 3, 4)) for c in (35, 105))))
        print(f'  margin of the median {LIMIT - q(k, .5):.0f} s, of the fastest tenth {LIMIT - q(k, .1):.0f} s')
    for what, kw in (('boss pulled at 540', dict(fix={ORDER[0]: 540})), ('boss pulled at 640', dict(fix={ORDER[0]: 640})), ('boss pulled at 750', dict(fix={ORDER[0]: 750})), ('damage exponent 0.4 after the boss', dict(exp=.4)), ('damage exponent 0.66 after the boss', dict(exp=.66))):
        k = key(run(n, 1, **kw)); print(f'this branch, {what}: key {q(k, .5):.0f} s ({q(k, .1):.0f}-{q(k, .9):.0f}), in time {100 * sum(x <= LIMIT for x in k) / n:.0f}%')
