"""Enemy forces and health by route part, ours (the guide's route) and the references (creatures that took their whole health). usage: uv run ... forces.py"""
import collections, sys, refs, simlib as Z
A = refs.A; S = Z.S; G, T, Sk, M, Y, H = 241813, 241814, 241816, 241808, 241809, 245855
FC = dict(S.FORCE); FC.update({H: 25, A.NANEA: 35, M: 8, G: 5, T: 7, Sk: 7, Y: 0})
P = [('route pulls 1-12', range(1, 13)), ('into The Hoardmonger', (13, 14)), ('15', (15,)), ('16-17', (16, 17)), ('18-20', (18, 19, 20)), ('21', (21,)), ('22', (22,)), ('23', (23,)), ('24', (24,)), ('25', (25,)), ('26', (26,)), ('27', (27,))]
hp = lambda e, L=S.HP: {H: 40.77e6}.get(e) or S.HP[e]
if __name__ == '__main__':
    tot = [0, 0]
    for n, ps in P:
        e = [S.SP[i][0] for p in ps for i in S.ROUTE.get(p, [])]; f, h = sum(FC[x] for x in e), sum(hp(x) for x in e) / 1e6
        if n != '22': tot[0] += f; tot[1] += h
        print(f'ours {n:22s} {len(e):2d} creatures {f:3d} forces {h:5.0f} M', dict(collections.Counter(e)))
    print('ours without 22, Nanea 35 added:', tot[0] + 35, 'forces', round(tot[1]), 'M')
    m = A.mpc()
    for rid in ('26582959', '27681167', '27596246', '27700909', '22980036'):
        name, out, F, dps, b = refs.rows(rid, m); print(name)
        t = 0; last = None
        for p, lo, hi in b:
            x = [v for v in F.values() if lo <= v[0] < hi and v[3] not in (A.HOARD, A.SENT, A.NAL)]
            f = sum(FC[v[3]] for v in x); t += f
            if x: print(f'  {p:22s} {len(x):2d} creatures {f:3d} forces', dict(collections.Counter(v[3] for v in x)))
        print('  total', t)
