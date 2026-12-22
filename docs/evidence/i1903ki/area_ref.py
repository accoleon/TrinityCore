"""Area rules read from logs: Spinning Crane Kick and Shado Over the Battlefield by enemies struck, Fuel on the Fire by distance and delay, Staggering Strikes by enemies struck, Tranquil Spirit at Expel Harm, how far lying spheres are at a Spinning Crane Kick.
usage: area_ref.py wcl-brew-12825.json wcl-talents.json"""
import json, math, bisect, collections as C, statistics as st, sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
B, T = json.load(open(sys.argv[1])), json.load(open(sys.argv[2])); q = lambda v: [round(x, 2) for x in st.quantiles(v, n=10)] if len(v) > 3 else [round(x, 2) for x in v]
def groups(ev, i, gap=25):
    g = []
    for x in sorted((x for x in ev if x['abilityGameID'] == i and x.get('unmitigatedAmount')), key=lambda x: x['timestamp']):
        if g and x['timestamp'] - g[-1][-1]['timestamp'] <= gap: g[-1].append(x)
        else: g.append([x])
    return g
def ap(r):
    a = sorted((x['timestamp'], x['attackPower']) for x in r['ev']['casts'] if x.get('attackPower')); t = [x[0] for x in a]
    return lambda u: a[max(0, bisect.bisect_right(t, u) - 1)][1] * (1 + r['ci']['versatilityDamageDone'] / 5400)
for i, src in ((107270, B + T), (451250, T), (148187, T), (325153, T), (1262159, T)):
    Z = C.defaultdict(list)
    for r in src:
        A = ap(r)
        for g in groups(r['ev']['dmg'], i): Z[len(g)].append(st.median(x['unmitigatedAmount'] for x in g) / A(g[0]['timestamp']))
    print(i, 'enemies struck: (casts, hit over attack power)', {n: (len(v), round(st.median(v), 3)) for n, v in sorted(Z.items()) if len(v) >= 3})
F = C.defaultdict(list); many = C.Counter(); far = []
for r in T:
    if 1262017 not in r['talents']: continue
    e = r['ev']; ks = groups(e['dmg'], 121253)
    for x in e['dmg']:
        if x['abilityGameID'] != 1262159 or 'x' not in x: continue
        c = [g for g in ks if 0 <= x['timestamp'] - g[0]['timestamp'] <= 4500]
        if not c: continue
        g = c[-1]; m = max(g, key=lambda y: y['unmitigatedAmount'])
        if 'x' in m: d = math.hypot(x['x'] - m['x'], x['y'] - m['y']) / 100; dt = x['timestamp'] - g[0]['timestamp']; F[min(5, dt // 500)].append(d); many[len(c) > 1] += 1
print('Fuel on the Fire: half seconds after Keg Smash: hits, yards from its main target', {k: (len(v), q(v)) for k, v in sorted(F.items())})
per = C.Counter()
for r in T:
    if 1262017 not in r['talents']: continue
    e = r['ev']; b = sorted((x['timestamp'], x['type']) for x in e['buffs'] if x['abilityGameID'] == 1262035)
    for t, ty in b:
        if ty in ('removebuff', 'removebuffstack'):
            h = C.Counter((x['targetID'], x.get('targetInstance')) for x in e['dmg'] if x['abilityGameID'] == 1262159 and 0 <= x['timestamp'] - t <= 4000); g = [k for k in groups(e['dmg'], 121253) if abs(k[0]['timestamp'] - t) < 100]
            per[len(g[0]) if g else 0, len(h), sum(h.values())] += 1
print('a spent charge: (enemies Keg Smash struck, enemies burnt, burns)', per.most_common(25))
S = C.defaultdict(list)
for r in T:
    if 387625 not in r['talents']: continue
    e = r['ev']; A = ap(r); tk = sorted((x['timestamp'], x['unmitigatedAmount'], x['hitPoints'] / x['maxHitPoints']) for x in e['hits'] if x['abilityGameID'] == 124255 and x.get('maxHitPoints')); tt = [x[0] for x in tk]; hits = sorted(x['timestamp'] for x in e['hits'] if x['abilityGameID'] != 124255); brew = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] in (119582, 121253, 205523, 322729)]
    for g in groups(e['dmg'], 205523):
        t = g[0]['timestamp']; i = bisect.bisect_right(tt, t)
        if not 1 <= i < len(tk) or any(tt[i - 1] - 5 <= h <= tt[i] for h in hits) or sum(abs(b - t) < 700 for b in brew) != 1: continue
        S[len(g)].append((tk[i - 1][1] - tk[i][1]) * 20 / A(t) / (1 + 2 * (1 - tk[i - 1][2])))
print('Staggering Strikes: enemies kicked: cleared over attack power, missing health taken out', {n: (len(v), q(v)) for n, v in S.items()})
E1 = []
for r in T:
    if 393357 not in r['talents']: continue
    e = r['ev']; tk = sorted((x['timestamp'], x.get('unmitigatedAmount') or 0) for x in e['taken'] if x['abilityGameID'] == 124255); tt = [x[0] for x in tk]
    for x in e['casts']:
        if x['abilityGameID'] != 322101: continue
        t = x['timestamp']; n = sum(1 for h in e['heal'] if h['abilityGameID'] == 124507 and abs(h['timestamp'] - t) < 60); i = bisect.bisect_right(tt, t)
        if 1 <= i < len(tk) and tk[i - 1][1]: E1.append((n, round(tk[i][1] / tk[i - 1][1], 3), round(.95 ** n, 3), round(.95 ** (n + 1), 3)))
print('Tranquil Spirit at Expel Harm: (spheres, next tick over the last, 0.95^n, 0.95^(n+1))', E1)
near = C.defaultdict(list)
for r in B:
    e = r['ev']; pos = sorted({(x['timestamp'], x['x'] / 100, x['y'] / 100, x.get('facing', 0) / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1}); pt = [p[0] for p in pos]; at = lambda t: pos[min(len(pos) - 1, bisect.bisect_left(pt, t))]
    sp = sorted((x['timestamp'], x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506)); he = sorted(x['timestamp'] for x in e['heal'] if x['abilityGameID'] in (124507, 178173)); eh = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322101]
    for x in e['casts']:
        t = x['timestamp']
        if x['abilityGameID'] != 322729 or any(-500 < y - t < 4000 for y in eh): continue
        n = sum(1 for s in sp if s[0] < t) - sum(1 for h in he if h < t)
        if not 1 <= n <= 5: continue
        live = [s for s in sp if s[0] < t][-n:]; p = at(t); d = []
        for s, a in live: c = at(s); f = c[3] + (-math.pi / 2 if a == 124503 else math.pi / 4); d.append(math.dist((c[1] + 1.5 * math.cos(f), c[2] + 1.5 * math.sin(f)), p[1:3]))
        ns = {s[0] for s in sp} | {s[0] + 1 for s in sp}; got = sum(1 for h in he if 0 <= h - t <= 2000 and h not in ns)
        near['spheres within 3 yd'].append((sum(a <= 3 for a in d), got)); near['within 8 yd'].append((sum(a <= 8 for a in d), got)); near['all'].append((n, got))
for k, v in near.items(): print('Spinning Crane Kick:', k, round(st.mean(a for a, _ in v), 2), 'taken in 2 s without a sixth', round(st.mean(b for _, b in v), 2), {n: (sum(a == n for a, _ in v), round(st.mean([b for a, b in v if a == n]), 2)) for n in sorted({a for a, _ in v})})
