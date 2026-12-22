"""The stored references as one pickle: creatures (first hit, death, health and place samples), player casts counted once, damage.
refs.py OUT.pkl [LOWEST_LEVEL]"""
import pickle, sys
from lib import *
out = {}
low = int(sys.argv[2]) if len(sys.argv) > 2 else 20
for x, lv in sorted(RUNS.items(), key=lambda k: -k[1]):
    if lv < low: continue
    r = ref(x); act, ab = r.master(); pl = r.players()
    owner = {a: v.get('petOwner') for a, v in act.items() if v.get('petOwner')}
    ent = {a: v.get('gameID') for a, v in act.items()}
    key = lambda e, w='target': (e[w + 'ID'], e.get(w + 'Instance') or 1)
    cr = {}; dmg = []; seen_dup = {}
    for e in r.events("DamageTaken", "Enemies", check=False):
        if 'targetID' not in e: continue
        s = owner.get(e.get('sourceID'), e.get('sourceID'))
        if s not in pl: continue
        k = key(e); t = round(r.fs(e['timestamp']), 3); am = e.get('amount', 0) + e.get('absorbed', 0)
        c = cr.setdefault(k, dict(entry=ent.get(k[0]), name=act[k[0]].get('name'), first=t, last=t, dead=None, max=0, hp=[], taken=0))
        c['last'] = t; c['taken'] += am
        if 'hitPoints' in e and e.get('resourceActor') == 2:
            c['max'] = max(c['max'], e.get('maxHitPoints', 0))
            if not c['hp'] or t - c['hp'][-1][0] >= 0.2: c['hp'].append((t, e['hitPoints'], e.get('x', 0) / 100, e.get('y', 0) / 100))
        dmg.append((t, s, e.get('abilityGameID'), k, am, bool(e.get('isAoE')), e.get('hitType')))
    for e in r.events("Deaths", "Enemies", check=False):
        if 'targetID' in e and key(e) in cr: cr[key(e)]['dead'] = round(r.fs(e['timestamp']), 3)
    casts = []; last = {}; twice = Counter()
    for e in r.events("Casts", "Friendlies", check=False):
        if e['type'] != 'cast' or e.get('sourceID') not in pl: continue
        t = r.fs(e['timestamp']); a = e['abilityGameID']; k = key(e) if e.get('targetID', -1) in act and e['targetID'] not in pl else None
        q = (e['sourceID'], ab.get(a)); p = last.get(q)
        if p and t - p < 0.3: twice[ab.get(a)] += 1; continue        # a cast and the cast it triggers, or one logged twice
        last[q] = t
        casts.append((round(t, 3), e['sourceID'], a, ab.get(a), k, e.get('x', 0) / 100, e.get('y', 0) / 100))
    enemy = [(round(r.fs(e['timestamp']), 3), e['type'], ent.get(e.get('sourceID')), key(e, 'source'), e['abilityGameID'], ab.get(e['abilityGameID']))
             for e in r.events("Casts", "Enemies", check=False) if e.get('sourceID') in act]
    kick = [(round(r.fs(e['timestamp']), 3), e.get('sourceID'), e.get('abilityGameID'), key(e), e.get('extraAbilityGameID'))
            for e in r.events("Interrupts", "Friendlies", check=False) if e['type'] == 'interrupt' and 'targetID' in e]
    aoe = [dict(contact=g.contact, stand=g.stand, creatures=g.creatures, last=g.last_contact) if hasattr(g, 'contact') else g for g in mpc.ref_gathers(r, 5)]
    out[x] = dict(level=lv, players=pl, names=ab, creatures=cr, damage=dmg, casts=casts, enemy=enemy, kicks=kick, gathers=aoe)
    print(x, lv, len(cr), len(casts), 'logged twice', dict(twice.most_common(12)))
pickle.dump(out, open(sys.argv[1], 'wb'))
