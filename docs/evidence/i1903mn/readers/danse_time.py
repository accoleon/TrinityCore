#!/usr/bin/env python3
"""danse_time.py: Danse Macabre 393969 against Shadow Dance 185313/185422 in the logs: seconds from the Dance's start to the buff's and between their ends; then the
ratio of noncritical hits (before the target's modifiers) with the buff to those without it in the same Dance state, per spell and log, controls included."""
import collections as C, statistics as S, sys
from abil import refs, mpc
sp = mpc.Spells(); allr = C.defaultdict(list)
q = lambda x: f'n {len(x)} 10% {sorted(x)[len(x)//10]:.2f} median {S.median(x):.2f} 90% {sorted(x)[len(x)*9//10]:.2f}' if x else '-'
for rid, r, end in refs():
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == 'Rogue-Subtlety']
    if not me: continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n}); iv = C.defaultdict(list); op = {}
    for e in r.events('Buffs', 'Friendlies', 0, end, check=False):
        a = e.get('abilityGameID')
        if e.get('targetID') in me and a in (393969, 185422, 185313, 121471):
            t = r.fs(e['timestamp'])
            if e['type'] == 'applybuff': op[a] = t
            elif e['type'] == 'removebuff' and a in op: iv[a].append((op.pop(a), t))
    for dn in (185422, 185313):
        s0, s1, ln, ld = [], [], [], []
        for a, b in iv[393969]:
            d = min(iv[dn], key=lambda d: abs(d[0] - a), default=None)
            if d and abs(d[0] - a) < 3: s0.append(a - d[0]); s1.append(b - d[1]); ln.append(b - a); ld.append(d[1] - d[0])
        if s0: print(rid, 'against', dn, '| starts later by', q(s0), '| ends later by', q(s1), '| lasts', q(ln), '| the Dance', q(ld))
    ev = C.defaultdict(lambda: [[], []])
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage' or e.get('sourceID') not in me or e.get('hitType') == 2 or not e.get('unmitigatedAmount'): continue
        b = {int(x) for x in (e.get('buffs') or '').split('.') if x}
        if 1236994 in b: continue
        ev[(e['abilityGameID'], 185422 in b, 121471 in b)][393969 in b].append(e['unmitigatedAmount'])
    for (s, dn, bl), (o, w) in sorted(ev.items()):
        if dn and len(o) >= 4 and len(w) >= 8: print(f"   {sp.name(s)[:34]:34s} {s} {'Dance' if dn else '-'}{'+Blades' if bl else ''}: without n {len(o)} {S.median(o):.0f}, with n {len(w)} {S.median(w):.0f}, ratio {S.median(w)/S.median(o):.3f}"); allr[s].append(S.median(w) / S.median(o))
print('medians over logs:', {f'{sp.name(s)} {s}': (round(S.median(v), 3), len(v)) for s, v in allr.items()})
