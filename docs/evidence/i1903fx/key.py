"""The simulated +24 key, by row, one correction after the other, then the route change, then what each open cause is worth. usage: python3 key.py [samples]

 merged strike   30% of the damage on a Spirit of Hunger, else the most health (the merged code); the old simulations strike the least health
 one walk        the way to route pulls 16 and 23 is in the row before them (measured from recordings) and in the stretch's own clock: taken out of the first
 offerings       the way from route pull 12 to The Hoardmonger: 153/210/338 s are old recordings with a second fight in the leg (leg.txt); without it 94/130/240
 packs out       route pull 16's lone 241813, route pull 18's three 241874, route pull 20's two 241872 at (4502, -5539)"""
import statistics as st, sys, simlib as Z, variants as V
L, S, X = Z.L, Z.S, Z.X; Q = L.q; N = int(sys.argv[1]) if len(sys.argv) > 1 else 200; LIMIT = 1921
T0 = L.T['to The Hoardmonger']
def run(walk, offer, out, boost=1.0, free=False):
    L.T['to The Hoardmonger'] = (94, 130, 240, T0[3]) if offer else T0
    Z.packs_out(out); kx, ks, rx, rs, sc = X.project, S.project, X.rate, S.rate, L.scale
    def scaled(*a): sc(*a); X.project = lambda *a: None; S.project = lambda *a: True
    if free: L.scale = scaled
    if boost != 1: X.rate = lambda f, m: rx(f, m) * (boost if len(f) >= 5 else 1); S.rate = lambda n, m: rs(n, m) * (boost if n >= 5 else 1)
    P = [Z.party(i)[0] for i in range(N)]; X.project, S.project, X.rate, S.rate, L.scale = kx, ks, rx, rs, sc
    if walk:
        for r in P: r['walk to route pull 16'] = max(0, r['walk to route pull 16'] - 17); r['to route pull 23'] = max(0, r['to route pull 23'] - 7)
    return P
if __name__ == '__main__':
    C = []
    for name, strike, a in (('old simulation', 0, (0, 0, 0)), ('merged strike', 1, (0, 0, 0)), ('+ one walk', 1, (1, 0, 0)), ('+ offerings', 1, (1, 1, 0)), ('+ packs out', 1, (1, 1, 1))): Z.strikes(bool(strike)); C.append((name, run(*a)))
    print('means\n| part | ' + ' | '.join(n for n, _ in C) + ' |\n|---|' + '---|' * len(C))
    for k in L.ORDER: print(f'| {k} | ' + ' | '.join(f'{st.mean(r[k] for r in P):.0f}' for _, P in C) + ' |')
    tot = lambda P: [sum(r.values()) for r in P]
    print('| key, mean | ' + ' | '.join(f'{st.mean(tot(P)):.0f}' for _, P in C) + ' |\n| key, median (10-90%) | ' + ' | '.join(f'{Q(tot(P), .5):.0f} ({Q(tot(P), .1):.0f}-{Q(tot(P), .9):.0f})' for _, P in C) + f' |\n| inside {LIMIT} s, no death | ' + ' | '.join(f'{100 * sum(x <= LIMIT for x in tot(P)) / N:.0f}%' for _, P in C) + ' |')
    d = [a - b for a, b in zip(tot(C[-1][1]), tot(C[-2][1]))]; print(f'packs out, the same draws: {st.mean(d):+.0f} s mean ({st.stdev(d) / N ** .5:.0f} standard error), {sum(x < 0 for x in d)} of {N} faster')
    base = st.mean(tot(C[-1][1]))
    for name, kw in (('damage at 5 or more creatures +10%', dict(boost=1.1)), ('+20%', dict(boost=1.2)), ('+30%', dict(boost=1.3)), ('every gather and overlap accepted', dict(free=True))):
        P = run(1, 1, 1, **kw); print(f'{name}: {st.mean(tot(P)) - base:+.0f} s; ' + ', '.join(f"{k} {st.mean(r[k] for r in P) - st.mean(r[k] for r in C[-1][1]):+.0f}" for k in ('route pulls 1-12', 'route pulls 16-21', 'route pulls 23-27')))
