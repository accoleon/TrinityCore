#!/usr/bin/env python3
"""bybuff.py SPEC SPELLS BUFFS [RUNS]: the logged noncritical hits before the target's own modifiers (`unmitigatedAmount`), median by which of the given buffs
the player carried, and for every other buff the ratio of the medians with and without it inside the most common group."""
import sys, collections as C, statistics as S
from abil import refs, mpc, RUNS
spec = sys.argv[1]; ids = set(map(int, sys.argv[2].split(','))); bf = [int(x) for x in sys.argv[3].split(',') if x]; runs = sys.argv[4].split(',') if len(sys.argv) > 4 else RUNS
sp = mpc.Spells()
for rid, r, end in refs(runs):
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == spec]
    if not me: continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n}); g = C.defaultdict(lambda: C.defaultdict(list)); ev = C.defaultdict(list); crit = C.defaultdict(lambda: [0, 0])
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage' or e.get('sourceID') not in me or e.get('abilityGameID') not in ids: continue
        b = frozenset(int(x) for x in (e.get('buffs') or '').split('.') if x); k = tuple(x in b for x in bf); c = crit[(e['abilityGameID'], k)]; c[0] += e.get('hitType') == 2; c[1] += 1
        if e.get('hitType') == 2 or not e.get('unmitigatedAmount'): continue
        g[e['abilityGameID']][k].append(e['unmitigatedAmount']); ev[(e['abilityGameID'], k)].append((b, e['unmitigatedAmount'], e.get('amount', 0) + e.get('absorbed', 0) + e.get('overkill', 0)))
    print('==', rid, r.label)
    for s, v in sorted(g.items()):
        for k, x in sorted(v.items(), key=lambda kv: -len(kv[1])):
            t = ev[(s, k)]; c = crit[(s, k)]
            print(f"{sp.name(s)[:30]:30s} {s} {'+'.join(sp.name(b) for b, y in zip(bf, k) if y) or 'none':50s} n {len(x):4d} median {S.median(x):8.0f}  10% {sorted(x)[len(x)//10]:8.0f}  90% {sorted(x)[len(x)*9//10]:8.0f}  after target {S.median(y[2] / y[1] for y in t):.2f}  crit {c[0]/c[1]*100:.0f}%")
        if '-v' in sys.argv:
            k = max(v, key=lambda k: len(v[k])); t = ev[(s, k)]
            for b in sorted(set().union(*[x[0] for x in t])):
                w = [x[1] for x in t if b in x[0]]; o = [x[1] for x in t if b not in x[0]]
                if len(w) >= 6 and len(o) >= 6: print(f'      {sp.name(b)} {b}: with {len(w)} without {len(o)} ratio {S.median(w)/S.median(o):.3f}')
