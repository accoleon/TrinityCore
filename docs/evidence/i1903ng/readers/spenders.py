#!/usr/bin/env python3
"""spenders.py [DB:RUNS]: the Elemental's spenders: each Elemental Blast and Earthquake cast with the enemies the party struck in the 3 s round it and within them
the ones the shaman struck; log first, then ours. Share of Elemental Blast by enemy count, and what the cast before it was."""
import sys, collections as C
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; EB, EQ = {117014}, {462620, 61882}
def show(name, casts, hits, v):
    s = C.defaultdict(set)
    for t, g in hits: s[int(t)].add(g)
    n = lambda t: len(set().union(*[s.get(int(t) + k, set()) for k in (-1, 0, 1)]))
    r = C.defaultdict(lambda: [0, 0]); prev = ''; seq = []
    for t, x in casts:
        if x in EB or x in EQ:
            k = n(t); k = k if k < 8 else 8 if k < 12 else 12
            r[k][x in EQ] += 1; seq.append((round(t), 'B' if x in EB else 'Q', n(t)))
    print(name, 'enemies: Blast/Earthquake', {k: f'{a}/{b}' for k, (a, b) in sorted(r.items())})
    if v: print('  ', ' '.join(f'{t}{k}{c}' for t, k, c in seq))
for rid, r, end in abil.refs(['26968381']):
    for dm, cs in abil.ref_side(r, end, 'Shaman-Elemental'):
        show(rid, cs, [(d[0], d[5]) for d in dm], True)
        nm = {}; print('  casts a minute of combat', sorted(((mpc.Spells().name(x), k) for x, k in C.Counter(x for _, x in cs).items()), key=lambda z: -z[1])[:22])
if len(sys.argv) > 1:
    for i, (dm, cs) in enumerate(abil.our_side(mpc.Ours(sys.argv[1]), 'Shaman-Elemental')): show(f'ours {i}', cs, [(d[0], d[5]) for d in dm], False)
