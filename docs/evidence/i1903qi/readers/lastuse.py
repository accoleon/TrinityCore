#!/usr/bin/env python3
"""lastuse.py DB:RUN ... - for the first deaths with the ability on top: seconds since the member's last use of each defensive (its cooldown beside it), ! = ready at the first hit of the last 4 s."""
import sys, json, collections
from deaths import deaths, HIT
DEF = {71: {118038: ('Die by the Sword', 85), 97462: ('Rallying Cry', 180), 23920: ('Spell Reflection', 25), 202168: ('Impending Victory', 25)},
       62: {414658: ('Ice Cold', 240), 45438: ('Ice Block', 240), 235450: ('Prismatic Barrier', 25), 342245: ('Alter Time', 50), 55342: ('Mirror Image', 120), 110959: ('Greater Invisibility', 120)},
       257: {19236: ('Desperate Prayer', 90), 586: ('Fade', 20)}, 261: {1966: ('Feint', 15), 5277: ('Evasion', 120), 31224: ('Cloak of Shadows', 120), 185311: ('Crimson Vial', 30)},
       262: {108271: ('Astral Shift', 90), 198103: ('Earth Elemental', 180)}}
AURA = {}
T = collections.Counter(); n = 0
for a in sys.argv[1:]:
    f = a.split(':')
    for d in deaths(f[0], int(f[1]), *(map(int, f[2].split("-")) if len(f) > 2 else (600, 1400))):
        if not d['top'] or d['top'][0][0][0] != HIT: continue
        c, g, sp = d['c'], d['g'], d['name'][1]; t1 = d['H'][0][0]; n += 1; out = []; any_ = False
        for s, (nm, cd) in DEF.get(sp, {}).items():
            q = "select max(t),count(*) from event_row where run_id=? and guid=? and instance_id=? and t<=? and feature='rotation' and type in ('cast','cast_verified','cast_unverified','defensive_order') and json_extract(payload,'$.spell')=?"
            r, used = c.execute(q, (d['run'], g, d['i'], d['t'], s)).fetchone()
            r2 = c.execute('select max(t) from member_aura where run_id=? and guid=? and instance_id=? and spell=? and what=0 and t<=?', (d['run'], g, d['i'], AURA.get(s, s), d['t'])).fetchone()[0]
            r = max((x for x in (r, r2) if x), default=None); used = used or r2
            if not used: continue
            ready = r is None or (t1-r)/1000 > cd; any_ |= ready and nm not in ('Impending Victory', 'Crimson Vial'); T[nm] += ready
            out.append(f"{nm} {'-' if r is None else round((d['t']-r)/1000)}/{cd}{'!' if ready else ''}")
        T['DEATHS WITH ONE READY'] += any_
        print(d['db'], f"i{d['i']}", round(d['x']), d['name'][0], sp, '; '.join(out))
print(n, dict(T))
