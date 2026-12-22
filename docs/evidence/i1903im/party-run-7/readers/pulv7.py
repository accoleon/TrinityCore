import sys
from common import *
TOT = C.Counter()
for P in parties():
    E = [(t, g, k, J(p)) for t, g, k, p, x, y in P['ev']]; who = {v: g for g, v in P['M'].items()}; tank = who['Brew']
    ent = {d.get('source_entry') for t, g, k, d in E if k == 'damage.taken' and d.get('spell') == 1240280}
    fights = C.defaultdict(list)
    for t, g, k, d in E:
        if k == 'damage.taken' and d.get('source_entry') == 241869: fights[d.get('source_guid')].append((t, g, d))
    for guid, v in fights.items():
        a, z = v[0][0], v[-1][0]; hit = any(g == tank and d.get('spell') == 1240280 for t, g, d in v); wipe = any(a <= w <= z + 15 for w in P['wipes'])
        TOT['fights'] += 1; TOT['with Pulverize on the tank'] += hit; TOT['with a wipe'] += wipe; TOT['Pulverize on tank and wipe'] += hit and wipe
    TOT['entries ' + str(ent)] += bool(ent)
print(dict(TOT))
