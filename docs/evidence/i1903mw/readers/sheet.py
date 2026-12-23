#!/usr/bin/env python3
"""sheet.py DB[:RUNS]: character sheets. The logs' CombatantInfo rating (the snapshot at the pull) and auras, and our Encounter.pull.stats event."""
import sys, json, collections as C
import abil
mpc = abil.mpc
KEYS = ('strength', 'agility', 'intellect', 'stamina', 'critMelee', 'critSpell', 'hasteMelee', 'mastery', 'versatilityDamageDone')
for rid, r, end in abil.refs(sys.argv[2].split(',') if len(sys.argv) > 2 else ['26968381']):
    pl = r.players(); seen = set()
    for n, q in r.pages.items():
        if 'CombatantInfo' not in q and 'includeCombatantInfo' not in q: continue
        d = r.cache.page(n)['data']['reportData']['report']
        for e in (d.get('events') or {}).get('data', []):
            if e.get('sourceID') in pl and e['sourceID'] not in seen and e.get('fight', r.fight) == r.fight:
                seen.add(e['sourceID']); print(rid, pl[e['sourceID']]['spec'], {k: e.get(k) for k in KEYS})
                print('   auras', [(a.get('ability'), a.get('name'), a.get('stacks')) for a in e.get('auras', [])])
        for lst in (((d.get('playerDetails') or {}).get('data') or {}).get('playerDetails') or {}).values():
            for p in lst:
                ci = p.get('combatantInfo')
                if isinstance(ci, dict) and ci.get('stats'): print(rid, 'details', p.get('type'), p.get('specs'), json.dumps(ci['stats']))
db = mpc.Ours(sys.argv[1])
for P in db.parties():
    for t, g, p in db.q(f"select t, guid, payload from event where run_id=? and type='stats' and t>=? and guid in ({','.join(map(str, P.members))}) order by t", P.run, P.start):
        d = json.loads(p); m = P.members[g]
        print(P.suffix, P.level, m['spec'], round((t - P.start) / 1000), {k: d[k] for k in ('encounter', 'primary', 'primary_value', 'crit', 'haste', 'mastery', 'versatility', 'item_level')})
