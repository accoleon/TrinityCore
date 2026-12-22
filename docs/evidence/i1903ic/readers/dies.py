"""dies.py PULLS.pkl: first moments a member other than the tank stands at 25 percent health or less inside a bellow's bleed: its health less the ticks left of what is on it, with the
healing the plan counts per member a second (h) or none, against whether it died within 6 s, with no raid cooldown from 6 s before to 1.5 s after."""
import sys; from common import *
T = C.defaultdict(lambda: [0, 0]); H = []
for P in load(sys.argv[1]):
    heal = [d['heal_per_sec'] for x, d in P['plan'] if d.get('heal_per_sec')]; h = st.median(heal) if heal else 0; H.append(h)
    raid = dedupe(P['raid']); B = bellows(P)
    for s in ('Resto', 'Arms', 'Outlaw', 'Feral'):
        W = [e for e in P['taken'] if e[1] == s]; last = -99
        for i, e in enumerate(W):
            x = e[0]
            if x < 0 or not e[7] or e[7] / e[8] > .25 or x - last < 8: continue
            b = max((b['t'] for b in B if b['t'] <= x + .1), default=None)
            last = x
            if any(x - 6 < r[0] < x + 1.5 for r in raid): continue
            left = 0; low = e[7]; lowh = e[7]
            if b is not None and x - b < 10:
                tick = [w for w in W if w[2] in BELLOW and w[10] == 'periodic' and b <= w[0] <= x]
                amt = tick[-1][6] + tick[-1][5] if tick else e[3] * .45
                tl = [w[0] for w in tick]; per = 1.0; nxt = (tl[-1] if tl else b) + per
                while nxt <= b + 10.2: left += amt; lowh = min(lowh, e[7] - left + h * (nxt - x)); nxt += per
            died = any(z == s and x < y <= x + 6 for y, z, _ in P['died'])
            for k, v in (('no healing', e[7] - left), ('healing h', lowh)):
                T[k, 'fatal' if v <= 0 else 'not fatal', 'in a bleed' if left else 'no bleed'][0] += 1; T[k, 'fatal' if v <= 0 else 'not fatal', 'in a bleed' if left else 'no bleed'][1] += died
print('heal per member a second the plan counts, median over pulls', round(st.median([x for x in H if x]) if any(H) else 0))
for k, v in sorted(T.items()): print(*k, '| moments', v[0], 'died', v[1], f'{v[1]/v[0]:.0%}')
