#!/usr/bin/env python3
"""Per side, the Feral's own auras (encounter_aura, self rows): applications/min, refreshes/min, uptime %, beside retail.

Usage: auras.py BOTS_EVENTS.sqlite REFERENCE.json side=enc,enc ...
"""
import json, sqlite3, sys
f, ref = sys.argv[1], sys.argv[2]
sides = [(s.split('=')[0], [int(x) for x in s.split('=')[1].split(',')]) for s in sys.argv[3:]]
db = sqlite3.connect(f'file:{f}?immutable=1', uri=True)
r = json.load(open(ref))
retail = {a['spell']: a for a in r['player_buffs']['Druid-Feral 1']['auras']}
ids = [69369, 405189, 449538, 135700, 441825, 441585, 1244483, 391876, 5217, 106951, 391882, 449646, 1263962, 1263939, 274837, 391873]
res = {}
for name, encs in sides:
    agg = {}; ptime = 0
    for e in encs:
        dur = db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
        for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=103', (e,)):
            ptime += dur
            for sp, apps, up, ref_ in db.execute('select spell, applications, uptime_ms, refreshes from encounter_aura where encounter=? and guid=? and source_guid=guid', (e, g)):
                a = agg.setdefault(sp, [0, 0, 0]); a[0] += apps; a[1] += up; a[2] += ref_
    res[name] = (agg, ptime)
print('aura      name                     retail apps/min upt%  | ' + ' | '.join(f'{n}: apps/min refr/min upt%' for n, _ in sides))
for sp in ids:
    ra = retail.get(sp, {})
    line = f"{sp:>8}  {ra.get('name', ''):24} {ra.get('per_min', 0):6.2f} {ra.get('uptime_pct', 0):5.1f}"
    for n, _ in sides:
        agg, pt = res[n]; a = agg.get(sp, [0, 0, 0])
        line += f' | {a[0]*60/max(pt,1):6.2f} {a[2]*60/max(pt,1):6.2f} {100*a[1]/1000/max(pt,1):5.1f}'
    print(line)
