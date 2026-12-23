"""size.py: what reaches the tank and the others over the rows, and the scatter of it, by how much the rows give in that window of 15 s (over the member's health a second), per specialization and era."""
import collections as C, math, statistics as st, sys, replay as R
R.rows(True); G = C.defaultdict(lambda: [0.0] * 5)
B = (0, .06, .12, .18, .25, .35, 9)
for f in R.F:
    if not R.clean(f): continue
    k = R.mult(f['level']) / R.mult(24); end = int(min([d[0] for d in f['deaths']] + [len(f['t_raw'])])); era = 'log' if f['src'] == 'ref' else 'now' if f['src'] in ('kt', 'mj') else 'before'
    if f['spec'] == 'Blood' and f['src'] == 'ref': f['maxhp'] = {'t': 1.75e6}
    for a in range(0, end - 14, 15):
        T = [[l for l in f['life'].values() if l[2] in R.SEED and l[0] <= i <= l[1]] for i in range(a, a + 15)]
        for side, j in (('tank', 0), ('others', 1)):
            rt = sum(R.SEED[l[2]][j] * k for t in T for l in t) / 15; sq = sum((R.SEED[l[2]][j] * k) ** 2 for t in T for l in t) / 15; pool = f['maxhp'].get('t', 1.5e6) if j == 0 else 4.2e6
            if rt < 1e4: continue
            who = [v for m, v in f['by'].items() if (m[0] == 't') == (j == 0)]; b = next(x for x in range(len(B) - 1) if rt / pool < B[x + 1]); g = G[side, f['spec'], era, b]
            g[0] += rt; g[2] += sum(sum(v[0][a:a + 15]) for v in who) / 15; g[4] += 1
            for v in who:
                w = [sum(v[0][x:x + 5]) / 5 - sum(v[1][x:x + 5]) / 5 for x in range(a, a + 15, 5)]; g[3] += sum(max(0, x) ** 2 for x in w) / 3 / len(who); g[1] += (sq if j == 0 else sq / 16) / len(who)
for k, g in sorted(G.items()): print(*k[:3], f'rows {B[k[3]]:.2f}+ of health a second | windows {g[4]:.0f} | reach {g[2] / g[0]:.2f} | root of twice the squared loss beyond the healing over the rows {math.sqrt(2 * g[3] / g[1]):.2f}')
print('pooled: side, specialization, eras | root over the rows, over reach (what the projection takes as the spread)')
for side, spec, eras in (('tank', 'Blood', ('now',)), ('tank', 'Blood', ('log',)), ('tank', 'Blood', ('now', 'log')), ('tank', 'Blood', ('before',)), ('tank', 'Brewmaster', ('before', 'now')), ('others', 'Blood', ('now',)), ('others', 'Blood', ('log',)), ('others', 'Blood', ('now', 'log')), ('others', 'Blood', ('before',)), ('others', 'Brewmaster', ('before', 'now'))):
    g = [sum(v[i] for k, v in G.items() if k[0] == side and k[1] == spec and k[2] in eras) for i in range(5)]; r = g[2] / g[0]; x = math.sqrt(2 * g[3] / g[1]); print(side, spec, '+'.join(eras), f'windows {g[4]:.0f} reach {r:.2f} root {x:.2f} spread {x / r:.2f}')
