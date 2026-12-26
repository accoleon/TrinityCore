"""The Primal Storm Elemental: summons (first act after 60 s of none), channels of Stormfury and their ticks, Wind Gusts and Call Lightnings, whole key. sf.py DB"""
from base import *
for s in logs('Shaman-Elemental') + ours(sys.argv[1]):
    E = {n: sorted({round(d[0], 1) for d in s.dmg if d[1] == 'Shaman-Elemental' and d[5] and SPELLS.name(d[2]) == n}) for n in ('Stormfury', 'Wind Gust', 'Call Lightning')}
    al = sorted(sum(E.values(), [])); su = []
    for t in al:
        if not su or t - su[-1][1] > 25: su.append([t, t])
        else: su[-1][1] = t
    ch = []
    for t in E['Stormfury']:
        if ch and t - ch[-1][-1] < 2.2: ch[-1].append(t)
        else: ch.append([t])
    dmg = sum(d[3] for d in s.dmg if d[1] == 'Shaman-Elemental' and SPELLS.name(d[2]) == 'Stormfury') / 1e6
    asc = [round(c[0]) for c in s.casts if c[1] == 'Shaman-Elemental' and SPELLS.name(c[2]) in ('Ascendance', 'Storm Elemental', 'Fire Elemental', 'Stormkeeper')]
    print(f'{s.name:9} up {len(su):2} times {sum(b_ - a for a, b_ in su):4.0f} s | channels {len(ch):2} ticks {C.Counter(len({round(x) for x in c}) for c in ch)} | gusts {len(E["Wind Gust"])} call {len(E["Call Lightning"])} | {dmg:.0f} M', [(round(a), round(b_ - a), sum(a <= c[0] <= b_ for c in ch)) for a, b_ in su][:14])
