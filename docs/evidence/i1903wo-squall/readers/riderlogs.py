"""riderlogs.py: the stairs of the stored logs. Per Grizzled Warbringer mount 245146 and rider 245148: the first blow of a player on each and by whom, the first act of each (cast or swing) and its target, the seconds between
mount and rider; per creature struck on the stairs (x > 4650, y > -4950) whose blow came first, tank or another."""
from logbase import *
import bisect
gap, firstswing, opener, ridert = [], collections.Counter(), collections.Counter(), collections.Counter()
for run in RUNS:
    try: L = Log(run); dmg = sorted((e for e in L.ev('DamageDone', 'Friendlies', None, None) if e['type'] == 'damage'), key=lambda e: e['timestamp']); take = sorted((e for e in L.ev('DamageTaken', 'Friendlies', None, None) if e.get('type') == 'damage'), key=lambda e: e['timestamp']); cast = sorted(L.ev('Casts', 'Enemies', None, None), key=lambda e: e['timestamp'])
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    tank = {g for g in L.pl if L.pl[g]['role'] == 'tank'}; who = lambda a: 'tank' if L.ow.get(a, a) in tank else 'member' if L.ow.get(a, a) in L.pl else 'other'
    hit, act = {}, {}
    for e in dmg:
        k = (e.get('targetID'), e.get('targetInstance') or 0)
        if L.ent(k[0]): hit.setdefault(k, e)
    for e in take + cast:
        k = (e.get('sourceID'), e.get('sourceInstance') or 0)
        if L.ent(k[0]) and (k not in act or e['timestamp'] < act[k]['timestamp']): act[k] = e
    swing = {}
    for e in take:
        k = (e.get('sourceID'), e.get('sourceInstance') or 0)
        if L.ent(k[0]) == 245148 and e.get('targetID') in L.pl and k not in swing: swing[k] = e
    for k, e in hit.items():
        p = L.at(L.ow.get(e['sourceID'], e['sourceID']), L.t(e))
        if p and p[0] > 4650 and p[1] > -4950: opener[(L.A.get(k[0]) or {}).get('name'), L.ent(k[0]), who(e['sourceID'])] += 1
    M = sorted((L.t(e), k) for k, e in hit.items() if L.ent(k[0]) == 245146); Q = sorted((L.t(e), k) for k, e in hit.items() if L.ent(k[0]) == 245148)
    print(run, 'mounts struck', [(round(t, 1), who(hit[k]['sourceID'])) for t, k in M], 'riders struck', [(round(t, 1), who(hit[k]['sourceID'])) for t, k in Q])
    print('   first acts: mounts', sorted((round(L.t(e), 1), e.get('type'), e.get('abilityGameID')) for k, e in act.items() if L.ent(k[0]) == 245146), 'riders', sorted((round(L.t(e), 1), e.get('type'), e.get('abilityGameID')) for k, e in act.items() if L.ent(k[0]) == 245148))
    print('   first hurt by a rider', sorted((round(L.t(e), 1), who(e['targetID']), e.get('abilityGameID')) for e in swing.values()))
    for e in swing.values(): firstswing[who(e['targetID']), e.get('abilityGameID')] += 1
print('first hurt by a rider', dict(firstswing))
t = collections.Counter()
for (n, i, w), v in sorted(opener.items(), key=lambda x: str(x)): t[w] += v; print('  opened', n, i, w, v)
print('all creatures of the stairs by first blow', dict(t))
