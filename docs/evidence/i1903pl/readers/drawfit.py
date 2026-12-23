"""drawfit.py: the seconds from the first creature fighting to the gather stacked on the tank, seen, against the way between the packs it took (30 yd tag, 8 yd a second) and against what was projected."""
import math, statistics as S, collections as C, units as U
R = U.R; G = C.defaultdict(list)
for f in R.load('no', 'nb', 'mj'):
    if f['o'].get('free') or f['o'].get('draw_s', -1) < 0: continue
    u = U.units(f)
    if not u: continue
    X, T = u; T = [sp for k, sp in X if k in T]; w = 0; prev = None
    for sp in T:
        c = U.SP[sp[0]][1:]
        if prev: w += max(0, math.dist(prev, c) - 30) / 8
        prev = c
    G[bool(f['d']['beside']), min(len(T), 9)].append((w, f['o']['draw_s'], f['d']['proj_draw_s']))
for k, v in sorted(G.items()): print('beside' if k[0] else 'alone', k[1], 'packs', len(v), '| way + 4 s: %.1f | seen: median %.1f, mean %.1f | projected %.1f' % (S.median(x[0] for x in v) + 4, S.median(x[1] for x in v), S.mean(x[1] for x in v), S.median(x[2] for x in v)))
A = [x for v in G.values() for x in v if x[1] < 60]
for lo, hi in ((0, 1), (1, 5), (5, 10), (10, 20), (20, 60)):
    v = [x for x in A if lo <= x[0] < hi]
    if v: print(f'way {lo}-{hi} s: {len(v)} | seen {S.mean(x[1] for x in v):.1f} (median {S.median(x[1] for x in v):.1f}) | way {S.mean(x[0] for x in v):.1f} | projected {S.mean(x[2] for x in v):.1f}')
mx = S.mean(x[0] for x in A); my = S.mean(x[1] for x in A); b = sum((x[0] - mx) * (x[1] - my) for x in A) / sum((x[0] - mx) ** 2 for x in A); print(f'seen = {my - b * mx:.1f} s + {b:.2f} x way')
print('mean square error, s: projected %.1f | way + 4: %.1f | line %.1f | 5 s + 1.3 way %.1f' % tuple(math.sqrt(S.mean((h(x) - x[1]) ** 2 for x in A)) for h in (lambda x: x[2], lambda x: x[0] + 4, lambda x: my - b * mx + b * x[0], lambda x: 5 + 1.3 * x[0])))
