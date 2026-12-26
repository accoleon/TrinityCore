"""ridgelogs.py: how the stored logs fight the ridge pack (Terra Rumbler 241911, Frigid Mauler 241872, Frostfang 241874) beside the unpulled Sentinel of Winter:
seconds, place and distance to the Sentinel of the tank and the melee while such a creature is struck, and the longest stretch a melee member deals no blow there."""
from logbase import *
BOSS = (4587.1, -5213.5); PACK = {241911, 241872, 241874}; MELEE = {'Arms', 'Fury', 'Subtlety', 'Outlaw', 'Assassination', 'Retribution', 'Feral', 'Enhancement', 'Havoc', 'Survival', 'Windwalker', 'Unholy', 'Frost'}
T, D, G = [], [], []
for run in RUNS:
    try:
        L = Log(run); ev = [e for e in L.ev('DamageDone', 'Friendlies', None, None) if e['type'] == 'damage']
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    pull = min((L.t(e) for e in ev if L.ent(e.get('targetID')) == 244100), default=None)
    if not pull: print(run, 'no Sentinel'); continue
    tank = next(g for g in L.pl if L.pl[g]['role'] == 'tank'); hit = {}
    for e in ev:
        t = L.t(e)
        if t < pull and L.ent(e.get('targetID')) in PACK and (p := L.at(tank, t)) and math.dist(p, BOSS) < 70: hit.setdefault(L.ow.get(e['sourceID'], e['sourceID']), []).append(t)
    all_ = sorted(t for v in hit.values() for t in v)
    if not all_: print(run, 'pack not fought within 70 yd'); continue
    a, b = all_[0], all_[-1]; near = [math.dist(L.at(tank, a + s), BOSS) for s in range(int(b - a) + 1) if L.at(tank, a + s)]
    line = [f"{run} {b-a:.0f} s until {pull-b:.0f} s before the pull; tank to Sentinel least/median {min(near):.0f}/{sorted(near)[len(near)//2]:.0f}"]; T.append(b - a); D.append(min(near))
    for g in L.pl:
        if L.spec(g) in MELEE and L.pl[g]['role'] not in ('healer', 'tank'):
            h = [a] + sorted(hit.get(g, [])) + [b]; gap = max(y - x for x, y in zip(h, h[1:])); G.append(gap)
            q = [math.dist(L.at(g, a + s), BOSS) for s in range(int(b - a) + 1) if L.at(g, a + s)]; line.append(f"{L.spec(g)} least {min(q, default=-1):.0f}, no blow {gap:.0f} s")
    print('; '.join(line))
for n, v in (('seconds', T), ('tank least yd', D), ('melee longest without a blow', G)): v.sort(); print(n, 'min/median/max', *(f'{x:.0f}' for x in (v[0], v[len(v)//2], v[-1])))
