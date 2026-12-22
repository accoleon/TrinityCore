"""Our stands with a Spirit of Hunger and three or more other enemies, second by second: each creature's health and the damage it took,
split into what a dealer's cast puts on its target alone and the rest. stands.py ours.pkl OUT.pkl refs.pkl"""
import pickle, sys, collections as C, statistics as st
K = pickle.load(open(sys.argv[1], 'rb'))
HP24 = {}                                           # entry -> maximum health at +24 (references), +20 by the level multiplier of the same table
R = pickle.load(open(sys.argv[3], 'rb'))
HP = {lv: {} for lv in (20, 24)}
for r in R.values():
    if r['level'] == 24:
        for c in r['creatures'].values(): HP[24][c['entry']] = max(HP[24].get(c['entry'], 0), c['max'])
f20 = [];
kills = C.defaultdict(list)
for k in K.values():
    tot = C.Counter(); dead = {}
    for t, g, d in k['rows']['damage.done']:
        if d['target_entry']: tot[d['target_guid']] += d['amount']
        if d['killed']: dead[d['target_guid']] = d['target_entry']
    for q, e in dead.items(): kills[k['level'], e].append(tot[q])
for (lv, e), v in kills.items():
    if lv == 20 and len(v) >= 3: HP[20][e] = st.median(v)
ratio = st.median(HP[20][e] / HP[24][e] for e in HP[20] if e in HP[24] and len(kills[20, e]) >= 8)
# hits of a spell on different creatures within 0.12 s: one means the cast strikes its target alone
near = C.defaultdict(list)
for k in K.values():
    by = C.defaultdict(list)
    for t, g, d in k['rows']['damage.done']:
        if d['target_entry']: by[g, d['spell'] or d['kind']].append((t, d['target_guid'], d['kind'], d['amount']))
    for (g, s), v in by.items():
        i = 0
        while i < len(v):
            j = i; q = set()
            while j < len(v) and v[j][0] - v[i][0] < .12: q.add(v[j][1]); j += 1
            near[k['members'].get(g), s].append((len(q), v[i][2], sum(z[3] for z in v[i:j]))); i = j
SINGLE = {s for s, v in near.items() if s[0] in ('Arms', 'Feral', 'Outlaw') and st.mean(x[0] for x in v) < 1.35 and not v[0][1].startswith('period')}
STRIKE = {}
for s, v in near.items():
    if s[0] == 'Arms' and 1.35 <= st.mean(x[0] for x in v) <= 2.05: STRIKE[s] = st.mean(x[0] for x in v)
print('Sweeping Strikes copies these on a second creature:', {k[1]: round(v, 2) for k, v in STRIKE.items()})
print('level 20 health over level 24: %.3f' % ratio)
for sp in ('Arms', 'Feral', 'Outlaw'):
    z = sum(sum(x[2] for x in v) for s, v in near.items() if s[0] == sp)
    print(sp, 'on the target alone:', ', '.join('%s %.1f%%' % (s[1], 100 * sum(x[2] for x in near[s]) / z) for s in sorted(SINGLE, key=lambda s: -sum(x[2] for x in near[s])) if s[0] == sp)[:300])
out = []
for i, k in K.items():
    lv = k['level']; cr = {}
    for t, g, d in k['rows']['damage.done']:
        if not d['target_entry']: continue
        c = cr.setdefault(d['target_guid'], dict(e=d['target_entry'], a=t, b=t, dead=None, tot=0)); c['b'] = t; c['tot'] += d['amount']
        if d['killed']: c['dead'] = t
    for q, S in cr.items():
        if S['e'] != 245855 or not S['dead']: continue
        a = S['a']; end = a + 150
        with_ = {z: c for z, c in cr.items() if c['a'] < S['dead'] and (c['dead'] or c['b']) > a and c['e'] not in (241812,)}
        if sum(1 for z, c in with_.items() if c['a'] < a + 10) < 4: continue
        n = int(max((c['dead'] or c['b']) for c in with_.values()) - a) + 1; n = min(n, 200)
        T = {z: dict(e=c['e'], a=c['a'] - a, dead=c['dead'] and c['dead'] - a, hp=c['tot'] if c['dead'] else max(HP[24].get(c['e'], c['tot']) * (ratio if lv == 20 else 1), c['tot']), before=0, area=[0] * n, by=C.defaultdict(lambda: [0] * n)) for z, c in with_.items()}
        lastHit = {}
        for t, g, d in k['rows']['damage.done']:
            z = d['target_guid']
            if z not in T: continue
            s = int(t - a) if t >= a else -1
            if s < 0: T[z]['before'] += d['amount']; continue
            if s >= n: continue
            sp = k['members'].get(g)
            y = (sp, d['spell'] or d['kind'])
            if y in STRIKE:                     # the first creature a strike hits is its target, the second one the copy
                if t - lastHit.get(y, (-9, 0))[0] > .12: lastHit[y] = (t, z); first = True
                else: first = lastHit[y][1] == z
                if first: T[z]['by'][sp][s] += d['amount']
                else: T[z]['area'][s] += d['amount']
                continue
            if y in SINGLE: T[z]['by'][sp][s] += d['amount']
            else: T[z]['area'][s] += d['amount']
        for z in T.values(): z['by'] = dict(z['by'])
        feast = [t - a for t, _, d in k['rows'].get('timeline.enemy_cast', []) if d['spell'] == 1238687 and a <= t <= S['dead']]
        deaths = [t - a for t, _, d in k['rows'].get('death.died', []) if a <= t <= a + n]
        out.append(dict(party=k['name'], level=lv, start=a, spirit=q, creatures=T, n=n, feast=feast, deaths=deaths))
        print(k['name'], lv, 'at %.0f s' % a, 'creatures', len(T), 'Spirit lives %.0f' % (S['dead'] - a), 'member deaths', len(deaths))
pickle.dump(out, open(sys.argv[2], 'wb')); print(len(out), 'stands')
