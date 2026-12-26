"""wakelogs.py: the stored logs: what struck Sentinel of Winter 244100 first and how long after the last blow on its ridge pack; where the healer's Healing Rain lay in the
60 s before (the middle of the players its pulse healed); every creature whose first event is Acid Rain 378597 or a blow of an Arcane Phoenix."""
from logbase import *
BOSS = (4587.1, -5213.5); PACK = {241911, 241872, 241874}; RAIN = {73921, 73920, 444995}
woke = collections.Counter(); first_n = 0
for run in RUNS:
    try:
        L = Log(run); ev = sorted((e for e in L.ev('DamageDone', 'Friendlies', None, None) if e['type'] == 'damage'), key=lambda e: e['timestamp'])
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    seen = {}
    for e in ev:
        k = (e.get('targetID'), e.get('targetInstance'), e.get('targetMarker') if False else None)
        if k not in seen: seen[k] = e
    first_n += len(seen); acid = [e for e in seen.values() if e.get('abilityGameID') == 378597]; woke[run] = len(acid)
    healer = next((g for g in L.pl if L.pl[g]['role'] == 'healer'), None)
    for e in acid: print('   ACID FIRST', run, round(L.t(e), 1), (L.A.get(e['targetID']) or {}).get('name'), L.ent(e['targetID']))
    b = next((e for e in ev if L.ent(e.get('targetID')) == 244100), None)
    if not b: print(run, 'no Sentinel'); continue
    t = L.t(b); last = max((L.t(e) for e in ev if L.t(e) < t and L.ent(e.get('targetID')) in PACK), default=t)
    nexts = [(round(L.t(e) - t, 2), (L.A.get(L.ow.get(e['sourceID'], e['sourceID'])) or {}).get('name') and L.spec(L.ow.get(e['sourceID'], e['sourceID'])), (L.A.get(e['sourceID']) or {}).get('name') if e['sourceID'] in L.ow else '', L.ab.get(e['abilityGameID'], {}).get('name') if isinstance(L.ab.get(e['abilityGameID']), dict) else L.ab.get(e['abilityGameID'])) for e in ev if L.ent(e.get('targetID')) == 244100][:4]
    where = {L.spec(g): round(math.dist(p, BOSS)) for g in L.pl if (p := L.at(g, t - 2))}
    print(run, 'healer', L.spec(healer), f'pull {t:.0f} s, {t - last:.1f} s after the pack;', 'first:', nexts, 'yd at -2 s', where)
    if L.spec(healer) != 'Restoration' or 'Shaman' not in L.pl[healer]['spec']: continue
    heal = [e for e in L.ev('Healing', 'Friendlies', max(0, t - 60) if False else None, None) if e.get('abilityGameID') == 73921 and -60 < L.t(e) - t < 20 and e.get('targetID') in L.pl]
    pulses = {}
    for e in heal: pulses.setdefault(round(L.t(e) * 5), []).append(e['targetID'])
    spots = []
    for k, g in sorted(pulses.items()):
        p = [q for x in g if (q := L.at(x, k / 5))]
        if p: spots.append((round(k / 5 - t, 1), round(math.dist((sum(x for x, _ in p) / len(p), sum(y for _, y in p) / len(p)), BOSS))))
    casts = [round(L.t(e) - t, 1) for e in L.ev('Casts', 'Friendlies', None, None) if e.get('abilityGameID') in (73920, 444995, 108287) and e['type'] == 'cast' and -90 < L.t(e) - t < 30]
    print('   Healing Rain casts, s from the pull', casts, 'pulses (s, yd of the healed from the boss)', spots[:70])
print('creatures struck', first_n, 'first struck by Acid Rain', sum(woke.values()))
