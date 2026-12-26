#!/usr/bin/env python3
"""stretch.py DB RUN INSTANCE FROM TO [STEP]: a party's health, own defensives and the creatures on it, second by second from the key's start; then each member's
defensives: every press in the key and whether it was ready at each death."""
import sqlite3, sys, json, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run, inst, a, b = map(int, sys.argv[2:6]); step = int(sys.argv[6]) if len(sys.argv) > 6 else 2
start, route = db.execute('select started_ms,route from keystone_run where run_id=? and instance_id=?', (run, inst)).fetchone()
kid, = db.execute('select id from keystone_run where run_id=? and instance_id=?', (run, inst)).fetchone()
mem = db.execute('select guid,spec,role from keystone_member where keystone_run=?', (kid,)).fetchall()
DEF = {22812: (45, 'Barkskin'), 61336: (180, 'SurvInst'), 48792: (120, 'Icebound'), 55233: (90, 'VampBlood'), 48707: (60, 'AMS'), 19236: (90, 'Desperate'), 586: (30, 'Fade'), 1966: (15, 'Feint'), 5277: (120, 'Evasion'),
       31224: (120, 'Cloak'), 185311: (30, 'Vial'), 108271: (90, 'Astral'), 104773: (180, 'UnendRes'), 108416: (60, 'DarkPact'), 235450: (25, 'PrismBar'), 342245: (60, 'AlterTime'), 45438: (240, 'IceBlock'), 55342: (120, 'Mirror'), 414660: (180, 'MassBar'),
       498: (60, 'DivProt'), 642: (300, 'DShield'), 118038: (120, 'DbtS'), 97462: (180, 'Rally'), 23920: (25, 'Reflect'), 190456: (12, 'IgnPain'), 115203: (360, 'Fort'), 322507: (45, 'CelInf'), 1241059: (45, 'CelInf2'), 22842: (36, 'Frenzied'), 102558: (180, 'Incarn'), 50334: (180, 'Berserk'),
       363916: (90, 'Obsidian'), 47585: (120, 'Dispersion'), 15286: (120, 'VampEmb'), 47788: (180, 'GuardianSp'), 33206: (180, 'PainSup'), 102342: (90, 'Ironbark'), 6940: (120, 'Sac'), 98008: (180, 'SLT'), 108280: (180, 'HTT'), 114052: (180, 'Ascend'), 31821: (180, 'AuraMast')}
sp = {g: s for g, s, r in mem}
press = {g: [((t - start) / 1000, DEF[s][1]) for t, s in db.execute('select t,spell from member_aura where run_id=? and guid=? and what=0 and instance_id=? order by t', (run, g, inst)) if s in DEF] for g in sp}
deaths = [((t - start) / 1000, g, s, src) for t, g, s, src in db.execute('select t,guid,spell,(select name from unit where id=source) from damage_taken where run_id=? and instance_id=? and killed=1 order by t', (run, inst))]
print(route, 'key', kid, 'deaths', [(round(t, 1), sp.get(g), s, n) for t, g, s, n in deaths])
for s in range(a, b, step):
    lo, hi = start + s * 1000, start + (s + step) * 1000
    hp = []
    for g in sp:
        r = db.execute('select hp,max_hp,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1', (run, g, lo, hi)).fetchone()
        taken = db.execute('select sum(health_removed) from damage_taken where run_id=? and guid=? and t>=? and t<?', (run, g, lo, hi)).fetchone()[0] or 0
        hp.append(f"{sp[g]}:{100 * r[0] // r[1] if r and r[1] else '-'}(-{100 * taken // r[1] if r and r[1] else '?'})")
    cr = collections.Counter(n for n, in db.execute('select u.name from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.t between ? and ? and c.hp>0 and c.target is not null group by c.unit', (run, inst, lo, hi)))
    pr = [f'{sp[g]} {n}' for g in sp for t, n in press[g] if s <= t < s + step]
    print(f'{s:5d} {" ".join(hp)} | {sum(cr.values())} {dict(cr)} | {pr}')
for g in sp: print(sp[g], 'presses', [(round(t), n) for t, n in press[g] if t < b])
