from base import *
for rn in ('26968381', '22980036'):
    r = ref('log-' + rn); pl = r.players()
    try: ev = list(r.events('CombatantInfo', 'Friendlies', check=False))
    except BaseException as e: ev = []; print(str(e)[:200])
    for e in ev:
        if e.get('sourceID') in pl: print(rn, pl[e['sourceID']]['spec'], {k: e.get(k) for k in ('critSpell', 'critMelee', 'hasteSpell', 'mastery', 'versatilityDamageDone', 'intellect', 'strength')}, len(e.get('auras') or []), [SPELLS.name(a['ability']) for a in e.get('auras') or []][:20])
