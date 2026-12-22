"""Retail: how long until the next start of the same spell / of any cast, by what stopped the cast (a kick, a stun or other control, nothing logged), and how the starts lie on a 1.2 s grid.
Usage: stops.py RETAIL.json"""
import collections as C, json, math, sys
from stops_rule import KICK
R = json.load(open(sys.argv[1]))
W = {1241214, 1297696, 1309919, 1246687, 1297778, 1246847}
same, anyb, seen = C.defaultdict(list), C.defaultdict(list), C.Counter(); kt = C.defaultdict(list); grid = C.defaultdict(list)
for x in R['units']:
    b = sorted([c for c in x['casts'] if c[2] == 'begin' and c[1] in W]); fin = [c for c in x['casts'] if c[2] == 'cast']
    for k, c in enumerate(b):
        nb = b[k + 1][0] if k + 1 < len(b) else 1e9
        i = next((v for v in x['ints'] if 0 <= v[0] - c[0] < 5 and v[0] <= nb + .01), None); f = any(v[1] == c[1] and 0 <= v[0] - c[0] < 5 and v[0] <= nb + .01 for v in fin)
        how = 'done' if f and not i else ('kick' if i[1] in KICK else f'cc {i[1]}') if i else 'none'
        if i: seen[i[1]] += 1; kt[how[:4]].append(i[0] - c[0])
        n = next((v[0] for v in b[k + 1:] if v[1] == c[1]), None)
        if n and n - c[0] < 60: same[c[1], how.split()[0]].append(n - c[0]); 
        if n and i and n - c[0] < 60: same[c[1], 'by ' + str(i[1])].append(n - i[0])
        if nb < 1e9 and nb - c[0] < 60: anyb[x['entry'], how.split()[0]].append(nb - c[0]); grid[how.split()[0]].append(nb - c[0])
        if nb < 1e9 and nb - c[0] < 60 and i: anyb[x['entry'], 'from the ' + how.split()[0]].append(nb - i[0])
q = lambda v, p: sorted(v)[int(round(p * (len(v) - 1)))]
print('interrupting spells', seen.most_common(60)); print('start to interrupt', {k: (len(v), round(q(v, .5), 2), round(q(v, .1), 2), round(q(v, .9), 2)) for k, v in kt.items()})
for n, D in (('same spell', same), ('any cast', anyb)):
    for k, v in sorted(D.items(), key=str):
        if len(v) > 14: print(n, k, len(v), 'p10/50/90', *(round(q(v, p), 2) for p in (.1, .5, .9)), ' '.join(f'{a}:{b}' for a, b in sorted(C.Counter(round(z / 1.215) for z in v).items())[:30]))
for k, v in grid.items():
    best = max((abs(sum(complex(math.cos(2 * math.pi * z / p), math.sin(2 * math.pi * z / p)) for z in v)) / len(v), p) for p in [i / 1000 for i in range(900, 1600)])
    print('grid', k, len(v), 'strongest period', best[1], 'concentration', round(best[0], 2))
