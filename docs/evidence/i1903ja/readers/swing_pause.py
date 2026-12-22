"""How a cast moves the caster's swings: every pair of swings of one creature at one target, by what it cast in between; `gap less cast` = the pair's gap less the time it was casting.
Usage: swing_pause.py RETAIL.json OURS.json"""
import collections as C, json, sys, casts_lib as L
q = lambda v, p: sorted(v)[int(round(p * (len(v) - 1)))]
for f in sys.argv[1:3]:
    D = json.load(open(f)); G = C.defaultdict(list); H = C.defaultdict(list); K = C.defaultdict(list)
    for x in D['units']:
        if x['entry'] not in L.NAME or x['entry'] in (245143, 245148, 245145): continue
        b = sorted(c for c in x['casts'] if c[2] == 'begin' for c in [c[:3]]); fin = [c for c in x['casts'] if c[2] == 'cast']; s = sorted(h[0] for h in x['hits'] if h[1] == 1); I = []
        for k, c in enumerate(b):
            nb = b[k + 1][0] if k + 1 < len(b) else 1e9
            i = next((v[0] for v in x['ints'] if 0 <= v[0] - c[0] < 8 and v[0] <= nb), None); e = next((v[0] for v in fin if v[1] == c[1] and 0 <= v[0] - c[0] < 8 and v[0] <= nb + .01), None)
            I.append((c[0], i or e, 'interrupted' if i else 'finished' if e else 'stopped'))
        for a, z in zip(s, s[1:]):
            d = z - a
            if not .05 < d < 14: continue
            m = [w for w in I if a - .02 <= w[0] < z]
            if not m: G['none'].append(d); K[x['entry'], 'none'].append(d)
            elif len(m) == 1 and m[0][1]:
                G[m[0][2]].append(d); H[m[0][2]].append(d - (m[0][1] - m[0][0])); K[x['entry'], m[0][2]].append(d - (m[0][1] - m[0][0]))
    print(f.split('/')[-1])
    for k in G:
        print('  ', k, len(G[k]), 'gap', *(round(q(G[k], p), 2) for p in (.1, .25, .5, .75, .9)), '| gap less cast', *(round(q(H[k], p), 2) for p in (.1, .25, .5, .75, .9)) if k in H else '')
        if k in H: print('       ', ' '.join(f'{a}:{b}' for a, b in sorted(C.Counter(round(v * 5) / 5 for v in H[k]).items()) if b > len(H[k]) / 60))
    for k, v in sorted(K.items()):
        if len(v) > 30: print('     ', L.NAME[k[0]], k[1], len(v), *(round(q(v, p), 2) for p in (.1, .25, .5, .75, .9)))
