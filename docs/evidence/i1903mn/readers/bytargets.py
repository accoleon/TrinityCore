#!/usr/bin/env python3
"""bytargets.py SPEC DB[:RUNS]: casts a minute and damage a second by the number of creatures the whole party strikes within 2 s of it (1, 2, 3-4, 5-7, 8+),
the reference, the other logs of the specialization, ours."""
import sys, bisect, collections as C
from abil import refs, ref_side, our_side, mpc
from bytargets_lib import party_ref, party_our, alive
B = ((1, 1), (2, 2), (3, 4), (5, 7), (8, 99))
which = lambda n: next((i for i, (a, b) in enumerate(B) if a <= n <= b), 0)


def acc(res, n, side, names):
    dm, cs = side; act = sorted({int(d[0]) for d in dm} | {int(c[0]) for c in cs if n.get(int(c[0]))})
    last = None
    for t in act:
        k = which(alive(n, t)); res['secs'][k] += min(3, t - last) if last is not None else 1; last = t
    for t, s, a, pet, *_ in dm: res['dmg'][('pet ' if pet else '') + names(s)][which(alive(n, t))] += a
    for t, s in cs:
        if n.get(int(t)) or n.get(int(t) + 1): res['cast'][names(s)][which(alive(n, t))] += 1


def new(): return dict(secs=[0] * 5, dmg=C.defaultdict(lambda: [0] * 5), cast=C.defaultdict(lambda: [0] * 5))


def main():
    spec, db = sys.argv[1:3]; sp = mpc.Spells(); R = [new(), new(), new()]; first = True
    for rid, r, end in refs():
        v = ref_side(r, end, spec)
        if not v: continue
        sp.names.update({k: n for k, n in r.master()[1].items() if n}); n = party_ref(r, end)
        for s in v: acc(R[0 if first else 1], n, s, sp.name)
        first = False
    o = mpc.Ours(db)
    for P in o.parties():
        if spec not in {m['spec'] for m in P.members.values()}: continue
        n = party_our(P); o2 = type('o', (), {'parties': lambda self, l, P=P: [P], 'rows': o.rows})()
        for s in our_side(o2, spec): acc(R[2], n, s, sp.name)
    print(spec, '| creatures', *[f'{a}-{b}' if b < 99 else f'{a}+' for a, b in B])
    for lab, x in zip(('ref', 'others', 'ours'), R): print(f'{lab:7s} seconds', *[f'{v:7.0f}' for v in x['secs']], '  k/s', *[f"{sum(d[i] for d in x['dmg'].values()) / max(x['secs'][i], 1) / 1000:7.0f}" for i in range(5)])
    for what, scale in (('cast', 60), ('dmg', .001)):
        print('\n' + ('casts a minute' if what == 'cast' else 'k a second')); keys = set().union(*[x[what] for x in R])
        tot = lambda k: max(sum(x[what][k]) / max(sum(x['secs']), 1) * scale if k in x[what] else 0 for x in R)
        for k in sorted(keys, key=lambda k: -tot(k)):
            if tot(k) < (0.6 if what == 'cast' else 3): continue
            print(f'{k[:28]:28s}', ' | '.join(' '.join(f'{(x[what][k][i] if k in x[what] else 0) / max(x["secs"][i], 1) * scale:6.1f}' for i in range(5)) for x in R))


main()
