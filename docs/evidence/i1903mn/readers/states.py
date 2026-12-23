#!/usr/bin/env python3
"""states.py DB: a Subtlety Rogue's noncritical hits as they landed (after the target's modifiers), median by state (Shadow Dance, Shadow Blades), the logs beside ours. Ours takes
the states from the casts of 185313 and 121471; the edges (the first 0.3 s, the last second) are left out."""
import sys, json, bisect, collections as C, statistics as S
from abil import refs, mpc
sp = mpc.Spells(); L = C.defaultdict(lambda: C.defaultdict(list)); O = C.defaultdict(lambda: C.defaultdict(list))
for rid, r, end in refs():
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == 'Rogue-Subtlety']
    if not me: continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n})
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage' or e.get('sourceID') not in me or e.get('hitType') == 2 or e.get('overkill') or not e.get('unmitigatedAmount'): continue
        b = {int(x) for x in (e.get('buffs') or '').split('.') if x}
        if 1236994 in b: continue
        L[0 if e['abilityGameID'] == 1 else e['abilityGameID']][(185422 in b, 121471 in b)].append(e.get('amount', 0) + e.get('absorbed', 0))
o = mpc.Ours(sys.argv[1])
for P in o.parties():
    for g, m in P.members.items():
        if m['spec'] != 'Rogue-Subtlety': continue
        cast = C.defaultdict(list)
        for t, s, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, P.last, ('rotation', 'cooldown', 'item'))): cast[s].append(t)
        def on(s, t, a, b):
            v = cast[s]; i = bisect.bisect_right(v, t) - 1; x = t - v[i] if i >= 0 else 1e9
            return True if a <= x < b else None if x < b + 3000 else False
        for t, _, d in o.rows([g], 'damage', 'done', P.start, P.last, P.run):
            if d.get('crit') or d.get('killed') or not d.get('target_entry') or on(1236994, t, 0, 30000): continue
            k = (on(185313, t, 100, 7000), on(121471, t, 100, 19000))
            if None not in k: O[d['spell']][k].append(d['amount'])
f = lambda x: f'{S.median(x):7.0f} n{len(x):<5d}' if len(x) >= 5 else ' ' * 14
print(' ' * 42, *[f'{n:^46s}' for n in ('no Dance: logs, ours, ratio', 'Dance', 'Dance and Blades', 'Blades')])
for s in sorted(L, key=lambda s: -sum(map(sum, L[s].values()))):
    if s not in O: continue
    row = []
    for k in ((False, False), (True, False), (True, True), (False, True)):
        a, b = L[s][k], O[s][k]; row.append(f"{f(a)} {f(b)} " + (f'{S.median(b) / S.median(a):.2f}' if len(a) >= 5 and len(b) >= 5 else '    '))
    print(f'{sp.name(s)[:34]:34s} {s:7d}', ' | '.join(row))
