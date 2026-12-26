"""ridercasts.py: what the Grizzled Warbringers' mount 245146 and rider 245148 (and Bonded Beasttamer 245145) do in the stored logs: every ability with hits, targets' role and how often the target is whom the mount's
last swing struck; seconds between two of a rider's strikes."""
from logbase import *
tot = collections.defaultdict(collections.Counter); dt = collections.defaultdict(list); same = collections.Counter(); amount = collections.defaultdict(list); struck = collections.Counter()
for run in RUNS:
    try: L = Log(run); take = sorted((e for e in L.ev('DamageTaken', 'Friendlies', None, None) if e.get('type') == 'damage'), key=lambda e: e['timestamp']); cast = L.ev('Casts', 'Enemies', None, None); dmg = L.ev('DamageDone', 'Friendlies', None, None)
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    for e in dmg:
        if e['type'] == 'damage' and L.ent(e.get('targetID')) in (245146, 245148): struck[L.ent(e['targetID'])] += 1
    role = lambda a: L.pl[a]['role'] if a in L.pl else 'other'
    name = lambda i: (L.ab.get(i) or {}).get('name') if isinstance(L.ab.get(i), dict) else L.ab.get(i)
    last, mount = {}, {}
    for e in take:
        i = L.ent(e.get('sourceID'))
        if i not in (245146, 245148): continue
        if i == 245146 and e['abilityGameID'] == 1: mount[e.get('sourceInstance') or 0] = e['targetID']
        tot[i][e['abilityGameID'], str(name(e['abilityGameID'])), role(e['targetID'])] += 1
        if e.get('unmitigatedAmount'): amount[i, e['abilityGameID'], role(e['targetID'])].append(e['unmitigatedAmount'])
        if i == 245148 and e['abilityGameID'] == 1311572:
            k = e.get('sourceInstance') or 0; t = L.t(e)
            if k in last and t - last[k] > .2: dt[i].append(round(t - last[k]))
            last[k] = t; same['tank' if role(e['targetID']) == 'tank' else 'other'] += 1
    for e in cast:
        i = L.ent(e.get('sourceID'))
        if i in (245146, 245148): tot[i]['cast', e['abilityGameID'], str(name(e['abilityGameID'])), e['type']] += 1
for i, v in tot.items():
    print(i, 'blows of players on it', struck[i])
    for k, n in v.most_common(): print('   ', n, *k)
print('unmitigated median', {k: sorted(v)[len(v) // 2] for k, v in amount.items()})
print('seconds between two 1311572 of one rider', collections.Counter(dt[245148]).most_common(10)); print(dict(same))
