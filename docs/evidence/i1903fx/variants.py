"""What each cause is worth in our simulated +24 key: the same 200 draws with one input changed. usage: python3 variants.py"""
import random, statistics as st, sys, simlib as Z
L, X, S = Z.L, Z.X, Z.S; N = 200; W = Z.WALKS
S.ROUTE[22] = [12195079, 12195080, 12195081, 12195082, 12195083]
def draw(i):
    L.scale(24, 8.1, 'fi'); r = random.Random(f'1903-{i}'); m = {k: r.choice(v) for k, v in S.DEC.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3; m['heal'] = L.HEALS[i % 3] * 1e3; return m
def first(m): return X.play(m, 'new', 1, 1, ahead=2)[0]
def snow(m, p=range(16, 22)): return S.play(m, p, (4242, -5284), 1, 1, 1, 19)[0]
def heart(m, p=range(23, 28)): return S.play(m, p, (4528, -4906), 1, 1, 1, None)[0]
Z.S.PART.update({24: 'h', 25: 'h', 26: 'h', 27: 'h'})
M = [draw(i) for i in range(N)]; q = lambda v, p=.5: sorted(v)[int(p * (len(v) - 1))]
def show(name, f, ms=M):
    v = [f(m) for m in ms]; print(f'{name:75s} {q(v):4.0f} ({q(v, .1):.0f}-{q(v, .9):.0f})', flush=True); return v
if __name__ == '__main__':
    Z.strikes('--old' not in sys.argv)
    print('route pulls 1-12'); show('as merged', first)
    keep = X.project; X.project = lambda *a: None; show('  every gather and overlap accepted (no survival limit)', first); X.project = keep
    show('  healing 365k a second free (the reference\'s best 20 s)', first, [dict(m, heal=365e3) for m in M])
    show('  damage at 2 and more creatures +15%', first, [dict(m, d1=m['d1'] * 1.15) for m in M])
    print('route pulls 16-21'); show('as merged', snow); keep2 = S.project; S.project = lambda *a: True; show('  no survival limit', snow); S.project = keep2
    show('  healing 365k', snow, [dict(m, heal=365e3) for m in M]); show('  with route pull 22, killed alone or overlapped', lambda m: snow(m, range(16, 23)))
    print('route pulls 23-27'); show('as merged', heart)
    for name, p in (('without 25 (747 forces)', (23, 24, 26, 27)), ('without 23 (749 forces)', (24, 25, 26, 27)), ('without 24 (743 forces)', (23, 25, 26, 27)), ('without 23, 25 (22 needed: 761)', (24, 26, 27)), ('without 23, 24, 25 (22 needed: 736)', (26, 27)), ('27 alone, 26 with Nalorakk (22 needed: 736)', (27,)), ('23-25 and 27, 26 with Nalorakk (768)', (23, 24, 25, 27)), ('23, 24, 27; 26 with Nalorakk, without 25 (747)', (23, 24, 27))):
        show('  ' + name, lambda m: heart(m, p))
