"""Whether the packs at the last offerings fit one gather: i1903ex's project() (a copy of ProjectFight) over 200 draws of the learned values.
usage: (cd ../i1903dt && python3 ../i1903ff/carry_fit.py)"""
import os, random, statistics as st, sys
B = os.environ.get('EV') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path[:0] = [B + '/i1903ex', B + '/i1903dt']
import overlap_sim as o
from proj import HP, G, T, S, H, UN, RT, RO, SPK
Y = 241809; M = 241808
rnd = random.Random(1903)
dec = dict(d1=[722, 731, 792, 818, 830, 844, 860, 875, 911], a=[.54, .57, .60, .60, .61, .62, .64, .65, .68], rt=[.28, .28, .29, .30, .33, .35, .37, .39, .43],
           ro=[.98, 1.0, 1.02, 1.06, 1.14, 1.19, 1.24, 1.32, 1.39], cap=[189, 201, 210, 227, 241, 251, 260, 274, 289], draw=[9, 9.7, 10.4, 11, 11.9, 12.5, 13, 13, 14.4])
def draw():
    m = {k: rnd.choice(v) for k, v in dec.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3; return m
P = [draw() for _ in range(200)]
SETS = {'first gather (4 G)': [G] * 4, 'first gather + Striker': [G] * 4 + [S], 'first gather + Striker + Spirit': [G] * 4 + [S, H], '14 (M, 2 Y)': [M, Y, Y], '453 (2 G, 2 T)': [G, G, T, T], '479 (2 G, T)': [G, G, T], 'Spirit 11000593': [H], '453 + 14': [G, G, T, T, M, Y, Y],
        '453 + 479': [G, G, T, T, G, G, T], '479 + 14': [G, G, T, M, Y, Y], '453 + 479 + 14': [G, G, T, T, G, G, T, M, Y, Y], '14 + Spirit': [M, Y, Y, H]}
for n, l in SETS.items():
    ok = []; why = {}
    for m in P:
        r = o.project([[e, HP[e], 0] for e in l], m, [o.HPM] * 5, m['draw'] * o.MARGIN)
        ok.append(r is None)
        if r: why[r[1]] = why.get(r[1], 0) + 1
    sec = []
    for m in P:
        f = [[e, HP[e], 0] for e in l]; t = 0
        while any(c[1] > 0 for c in f): al = [c for c in f if c[1] > 0]; o.hit(al, o.rate(al, m) * .5); t += .5
        sec.append(t)
    print(f"{n:32s} {len(l):2d} creatures, {sum(HP[e] for e in l) / 1e6:5.0f}M health: fits {100 * st.mean(ok):3.0f}% of draws, refused {why}; dies in {st.median(sec):.0f} s")
