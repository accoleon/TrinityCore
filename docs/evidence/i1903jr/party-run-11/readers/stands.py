"""stands.py DB RUN: every gather's stand, per party level, the gathers of route pulls 20 and 21 apart. together: seconds from the chain's `stand` row to the
first `stand_pack` row of the tank with 90 % of the fighting creatures near it, within 30 s. reach: the share of melee damage dealers' positions, from 10 s
after the stand to the last `stand_pack` row within 60 s, farther than 7 yd from every creature of the pack."""
import sys, math, bisect, statistics as st, collections as C
from common import *
db, R = sys.argv[1], int(sys.argv[2])
A = C.defaultdict(list)
for P in parties():
    E = [(t, g, k, J(p), x, y) for t, g, k, p, x, y in P['ev']]
    who = {v: g for g, v in P['M'].items()}; tank = who['Brew']; melee = [who[m] for m in ('Feral', 'Arms', 'Outlaw') if m in who]
    pos = C.defaultdict(list)
    for t, g, k, d, x, y in E:
        if x: pos[g].append((t, x, y))
    stands = {}; pulls = {}
    for t, g, k, d, x, y in E:
        if k == 'pull.chain' and d.get('result') == 'stand': stands.setdefault(d['chain'], t)
        if k == 'pull.capacity' and d.get('result') == 'decide': pulls[d['chain']] = {int(v.split('.')[0]) for v in d.get('route_pulls', '').split(',') if v}
    for c, S in stands.items():
        rows = [(t, d) for t, g, k, d, x, y in E if k == 'pull.stand_pack' and g == tank and d.get('chain') == c and S <= t <= S + 60]
        if not rows or max(d['fighting'] for t, d in rows) < 3: continue
        together = next((t - S for t, d in rows if t <= S + 30 and d['fighting'] and d['near'] >= .9 * d['fighting']), None)
        nn = out = 0
        for g in melee:
            v = pos[g]
            for t, d in rows:
                u = [tuple(float(a) for a in s.split(':')[1:3]) for s in d['units'].split(';') if s]
                if t < S + 10 or len(u) < 3: continue
                i = bisect.bisect_left(v, (t,)); q = min(v[max(0, i - 1):i + 1], key=lambda q: abs(q[0] - t), default=None)
                if q and abs(q[0] - t) <= .7: nn += 1; out += min(math.dist(q[1:3], w) for w in u) > 7
        kind = 'pulls 20/21' if pulls.get(c, set()) & {20, 21} else 'other'
        A[P['lv'], kind].append((together, out / nn if nn else None))
for k in sorted(A):
    v = A[k]; t = sorted(a for a, b in v if a is not None); r = [b for a, b in v if b is not None]
    print(f"+{k[0]} {k[1]}: stands {len(v)}; 90 % within 8 yd after median {st.median(t):.1f} s ({len(t)} reached, {len(v) - len(t)} not in 30 s); melee out of reach median {100 * st.median(r):.1f} %, mean {100 * st.mean(r):.1f} %")
