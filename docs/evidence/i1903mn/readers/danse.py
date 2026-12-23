#!/usr/bin/env python3
"""danse.py: a logged Subtlety Rogue's noncritical hits in Shadow Dance (185422 up, no Shadow Blades, no potion) before the target's modifiers, by how many different
combo point attacks went before the hit since the Dance began (the hit's own cast counted). Each hit is divided by the player's median of the same spell at the lowest count."""
import sys, bisect, collections as C, statistics as S
from abil import refs, mpc
ATT = {53: 1, 185438: 2, 197835: 3, 426591: 4, 196819: 5, 441776: 6, 319175: 7, 280719: 8, 114014: 9, 5938: 10, 1833: 11, 408: 12, 315496: 13}
HIT = {185438: 185438, 197835: 197835, 53: 53, 196819: 196819, 319175: 319175, 319190: 319175, 462241: 441776, 462242: 441776, 462243: 441776, 282449: 280719, 280720: 280719, 1264397: 0, 426593: 0, 441144: 0, 1269205: 0, 1269565: 0, 1269560: 0}
sp = mpc.Spells(); pool = C.defaultdict(lambda: C.defaultdict(list))
for rid, r, end in refs():
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == 'Rogue-Subtlety']
    if not me: continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n})
    casts = sorted((r.fs(e['timestamp']), e['abilityGameID']) for e in r.events('Casts', 'Friendlies', 0, end) if e.get('sourceID') in me and e['type'] == 'cast')
    bf = [(r.fs(e['timestamp']), e['type']) for e in r.events('Buffs', 'Friendlies', 0, end, check=False) if e.get('targetID') in me and e.get('abilityGameID') == 185422 and e['type'] in ('applybuff', 'removebuff')]
    dances = []; st = None
    for t, ty in bf:
        if ty == 'applybuff': st = t
        elif st is not None: dances.append((st, t)); st = None
    for e in mpc.ref_damage_events(r, 0, end):
        s = e.get('abilityGameID')
        if e['type'] != 'damage' or e.get('sourceID') not in me or s not in HIT or e.get('hitType') == 2 or not e.get('unmitigatedAmount'): continue
        b = {int(x) for x in (e.get('buffs') or '').split('.') if x}
        if 185422 not in b or 121471 in b or 1236994 in b: continue
        t = r.fs(e['timestamp']); d = next((d for d in dances if d[0] - .05 <= t <= d[1] + .1), None)
        if not d: continue
        used = {a for x, a in casts if d[0] - .05 <= x <= t + .02 and a in ATT}
        pool[s][(rid, len(used), 393969 in b)].append(e['unmitigatedAmount'])
for s, v in pool.items():
    print(sp.name(s), s)
    for with_ in (False, True):
        line = C.defaultdict(list)
        for (rid, k, w), x in v.items():
            if w == with_: line[k] += x
        for k in sorted(line):
            x = sorted(line[k])
            if len(x) >= 4: print(f"   {'buff' if with_ else 'none'} attacks {k}: n {len(x):4d} median {S.median(x):8.0f} 25% {x[len(x)//4]:8.0f} 10% {x[len(x)//10]:8.0f}")
