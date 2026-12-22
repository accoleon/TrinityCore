"""The same three rules on another map: The Venomous Abyss trash (raid, normal), from the stored spawn-recon logs. Swings round an interrupted cast, the wait after a control, the 1.2 s grid.
Usage: other_map.py LOGS.json"""
import collections as C, json, math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'i1903al')); import recon
from stops_rule import KICK
w = recon.wcllib.GuardedWcl(recon.CACHE, offline=True, reserve=0, wait=False, log=lambda m: None)
M = json.load(open(sys.argv[1]))['meta']['reports']; q = lambda v, p: round(sorted(v)[int(round(p * (len(v) - 1)))], 2)
ok = C.Counter(); after, sw, swf, same, grid = C.defaultdict(list), [], [], C.defaultdict(list), []
for r in M:
    for f in r['fights']:
        try: rep = recon.load(w, r['code'], f, False)
        except Exception as x: ok[str(x)[:40]] += 1; continue
        ok['read'] += 1; U = C.defaultdict(lambda: dict(b=[], f=[], i=[], s=[]))
        act = {a['id']: a for a in rep['meta']['masterData']['actors']}; k = lambda e, s: (e.get(s + 'ID'), e.get(s + 'Instance') or 1); T = lambda e: e['timestamp'] / 1000
        for e in rep['casts']: U[k(e, 'source')]['b' if e['type'] == 'begincast' else 'f'].append((T(e), e['abilityGameID']))
        for e in rep['interrupts']: U[k(e, 'target')]['i'].append((T(e), e['abilityGameID']))
        for e in rep['damage']:
            if e['abilityGameID'] == 1: U[k(e, 'source')]['s'].append((T(e), e['targetID']))
        for u, x in U.items():
            if not act.get(u[0]) or act[u[0]].get('petOwner'): continue
            b, s = sorted(x['b']), sorted(x['s']); I = []
            for n, c in enumerate(b):
                nb = b[n + 1][0] if n + 1 < len(b) else 1e12
                i = next((v for v in x['i'] if 0 <= v[0] - c[0] < 8 and v[0] <= nb), None); e = next((v[0] for v in x['f'] if v[1] == c[1] and 0 <= v[0] - c[0] < 8 and v[0] <= nb + .01), None)
                how = ('kick' if i[1] in KICK else 'control') if i else 'finished' if e else 'none'; I.append((c[0], i[0] if i else e, how))
                m = next((v[0] for v in b[n + 1:] if v[1] == c[1]), None)
                if m and m - c[0] < 90: same[c[1], how].append(m - c[0])
                if nb < 1e12 and nb - c[0] < 60: after[how].append(nb - (i[0] if i else c[0])); grid.append(nb - c[0])
            for a, z in zip(s, s[1:]):
                m = [v for v in I if a[0] - .02 <= v[0] < z[0]]
                if z[0] - a[0] < 14 and len(m) == 1 and m[0][1]: (sw if m[0][2] in ('kick', 'control') else swf).append(z[0] - a[0] - (m[0][1] - m[0][0]))
print(dict(ok))
for n, v in (('swing gap less the interrupted cast', sw), ('swing gap less the finished cast', swf)):
    if v: print(n, len(v), 'p10/25/50/75/90', *(q(v, p) for p in (.1, .25, .5, .75, .9)))
for h, v in after.items(): print('to the next start after', h, len(v), *(q(v, p) for p in (.1, .5, .9)))
for h, v in sorted(same.items(), key=str):
    if len(v) > 9: print(h, len(v), *(q(v, p) for p in (.1, .5, .9)))
best = max((abs(sum(complex(math.cos(2 * math.pi * z / p), math.sin(2 * math.pi * z / p)) for z in grid)) / max(1, len(grid)), p) for p in [i / 1000 for i in range(900, 1600)]); print('grid', len(grid), best)
