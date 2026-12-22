"""volleys.py SET...: every Glacial Tomb volley of the Avatar with at least three members alive and in reach. Seconds each member stays
entombed (last tick + 1), how the damage on the tombs is spread, who the Pulverize after it hits (entombed at its end or not), the yards from the tank."""
import sys, statistics as st
from afights import *
q = lambda v, p: sorted(v)[min(len(v) - 1, int(p * len(v)))] if v else float('nan')
for s in sys.argv[1:]:
    H = collections.defaultdict(list); hit = collections.Counter(); N = 0; pul = 0; near = [0, 0]; rate = []; allfree = []; brk = []; idle = []; fl = []
    tankhits = 0; hitents = 0; loss = []; split = []; first = []
    for f in fights(s):
        fl.append(f); B = {m: g for g, m in f['M'].items()}; nx = [v['land'] for v in f['vol']][1:] + [1e9]; dead = lambda m, t: any(a <= t and b == m for a, b in f['deaths'])
        pv = [(t, xy) for t, sp, xy, d in f['ecasts'] if sp == PULV]
        for v, z in zip(f['vol'], nx):
            t = v['land']
            if len(v['held']) < 3: continue
            N += 1; T = tomb_strikes(f, v, z); T = {u: x for u, x in T.items() if sum(x[3].values()) > 5e3}
            for m, h in v['held'].items(): H[m].append(h + 1)
            allfree.append(max(v['held'].values()) + 1); first.append(min(x[0] for x in T.values()) if T else 9)
            tot = sum(sum(x[3][m] for m in ('Feral', 'Arms', 'Outlaw', 'Brew', 'Resto')) for x in T.values())
            a = [r for r in f['done'] if t <= r[0] < t + 4]
            D = lambda c: sum(r[4] for r in a if c(r)) / 4e6
            rate.append((D(lambda r: r[3] == TOMBN), D(lambda r: r[3] != TOMBN)))
            p = next(((a, xy) for a, xy in pv if t < a < t + 8), None)
            if p:
                pul += 1; e = p[0] + 4
                for r in f['taken']:
                    if r[3] == PULV and p[0] < r[0] < p[0] + 7:
                        ent = v['held'].get(r[1], -9) + 2 >= e - t; hit[r[1], 'in its tomb' if ent else 'free'] += 1; loss.append(100 * (r[4] + r[5]) / r[7])
    print(f"{s}: fights {len(fl)}, volleys {N}, followed by a Pulverize {pul}; hits {sum(hit.values())}: {dict(hit)}; hit size % of health median {q(loss, .5):.0f}")
    print('   entombed s (last tick + 1) median/p90:', {m: (round(q(v, .5), 1), round(q(v, .9), 1), len(v)) for m, v in H.items()}, '| all free', round(q(allfree, .5), 1), round(q(allfree, .9), 1))
    print(f"   M/s on tombs, on others in the first 4 s: median {q([a for a, b in rate], .5):.2f} {q([b for a, b in rate], .5):.2f}")
