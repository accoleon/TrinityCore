#!/usr/bin/env python3
"""heroic.py: each logged Heroic Strike 1269383 hit group with another creature struck around it: the delay to the next Concussive Slam 1300660 group within 0.6 s, whether that
Slam struck the Heroic Strike's target, and its noncritical size against the Slam's own; how many of the strike's own creatures each Slam struck."""
import collections as C, statistics as S
from abil import refs, mpc
D, own, a, b, none, tot, one = [], [0, 0], [], [], 0, 0, C.Counter()
for rid, r, end in refs():
    me = [x for x, p in r.players().items() if p['spec'] == 'Warrior-Arms']
    if not me: continue
    ev = sorted(((r.fs(e['timestamp']), e['abilityGameID'], (e.get('targetID'), e.get('targetInstance')), e) for e in mpc.ref_damage_events(r, 0, end) if e['type'] == 'damage' and e.get('sourceID') in me and e['abilityGameID'] in (1269383, 1464, 1300660)), key=lambda x: x[0])
    last = -1
    for t, s, k, e in ev:
        if s == 1269383 and t - last > .05:
            last = t; prim = {x[2] for x in ev if x[1] == s and 0 <= x[0] - t < .05}; c = [x for x in ev if x[1] == 1300660 and .15 <= x[0] - t < .6]
            tot += 1
            if not c: none += 1; continue
            c = [x for x in c if x[0] - c[0][0] < .06]; D.append(c[0][0] - t); own[bool(prim & {x[2] for x in c})] += 1; one[(s, len(prim), len(prim & {x[2] for x in c}))] += 1
            a += [x[3]['unmitigatedAmount'] for x in c if x[3].get('hitType') != 2 and len(c) <= 4 and x[3].get('unmitigatedAmount')]
        elif s == 1464:
            c = [x for x in ev if x[1] == 1300660 and abs(x[0] - t) < .1]; p = {x[2] for x in ev if x[1] == s and abs(x[0] - t) < .05}
            if c: one[(s, len(p), len(p & {x[2] for x in c}))] += 1
            if 0 < len(c) <= 4: b += [x[3]['unmitigatedAmount'] for x in c if x[3].get('hitType') != 2 and x[3].get('unmitigatedAmount')]
D.sort(); print('Heroic Strikes', tot, 'without a Slam after', none, 'delay 1/10/50/90/99 %:', [round(D[int(len(D) * q)], 3) for q in (.01, .1, .5, .9, .99)], 'the Slam strikes the primary target: no, yes', own)
print('noncritical median, up to 4 struck: after Heroic Strike', S.median(a), len(a), 'after Slam', S.median(b), len(b))
print('(spell, creatures it struck, of them struck by the Concussive Slam):', sorted(one.items()))
