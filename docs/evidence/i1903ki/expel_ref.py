"""Expel Harm in the ranked runs: health and spheres at the cast, the spheres' heal with and without Strength of Spirit, the damage 115129 against the heal."""
import json, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); q = lambda v: [round(x, 3) for x in st.quantiles(v, n=10)] if len(v) > 3 else v
tot = lambda x: x.get('amount', 0) + x.get('overheal', 0) + x.get('absorbed', 0)
free, eh, hp, ly, ratio, base, exp, tg, gap, ehm = [], [], [], [], [], [], [], C.Counter(), [], []
for r in o:
    e = r['ev']; vers = 1 + r['ci']['versatilityDamageDone'] / 5400
    ex = [x for x in e['casts'] if x['abilityGameID'] == 322101]; H = sorted(e['heal'], key=lambda x: x['timestamp']); T = [x['timestamp'] for x in H]
    ev = sorted([(x['timestamp'], 1) for x in e['casts'] if x['abilityGameID'] in (124503, 124506)] + [(x['timestamp'], -1) for x in H if x['abilityGameID'] in (124507, 178173)])
    ET = [x[0] for x in ev]; cum = [0]
    for _, d in ev: cum.append(cum[-1] + d)
    gap += [(b['timestamp'] - a['timestamp']) / 1000 for a, b in zip(ex, ex[1:])]; used = set()
    for x in ex:
        t = x['timestamp']; i, j = bisect.bisect_left(T, t - 20), bisect.bisect_right(T, t + 400)
        g = [(k, H[k]) for k in range(i, j) if H[k]['abilityGameID'] in (124507, 322101)]; used |= {k for k, _ in g}
        b = [h for _, h in g if h['abilityGameID'] == 322101]
        if not b: continue
        first = b[0]; h0 = (first['hitPoints'] - first['amount']) / first['maxHitPoints']
        hp.append(h0); ly.append(cum[bisect.bisect_left(ET, t - 5)]); s = [h for _, h in g if h['abilityGameID'] == 124507]
        ex_ = [tot(h) / h['attackPower'] / vers / (2 if h['hitType'] == 2 else 1) for h in s]; base.append(tot(first) / first['attackPower'] / vers / (2 if first['hitType'] == 2 else 1))
        eh += [(h0, v) for v in ex_[:5]]; ehm.append((h0, base[-1]))
        d = [y for y in e['dmg'] if y['abilityGameID'] == 115129 and 0 <= y['timestamp'] - t <= 600]
        if len(d) == 1: ratio.append((len(s), (d[0].get('unmitigatedAmount') or d[0]['amount']) / (sum(tot(h) for h in s) + tot(first)), d[0]['hitType'], (d[0].get('unmitigatedAmount') or d[0]['amount']) / tot(first)))
    for k, h in enumerate(H):
        if k in used: continue
        v = tot(h) / h['attackPower'] / vers / (2 if h['hitType'] == 2 else 1)
        if h['abilityGameID'] == 124507: free.append(v)
        if h['abilityGameID'] == 178173: exp.append(v); tg[h['targetID'] == h['sourceID']] += 1
print('casts', len(hp), 'a run', round(len(hp) / len(o), 1), 'health at the cast', q(hp)); print('spheres lying', C.Counter(ly), 'seconds between casts', q(gap))
print('sphere heal over attack power and versatility: taken alone', q(free)); print('ran out', q(exp), 'on the monk', tg)
for lo, hi in ((0, .3), (.3, .5), (.5, .7), (.7, .9), (.9, 1.01)): v = [x for h, x in eh if lo <= h < hi]; w = [x for h, x in ehm if lo <= h < hi]; print('by Expel Harm, health', lo, hi, len(v), round(st.median(v), 3) if v else None, 'Expel Harm itself', round(st.median(w), 3) if w else None)
for c in (1, 2): print('115129 over the whole heal, hit type', c, q([x[1] for x in ratio if x[2] == c]), 'over Expel Harm alone', q([x[3] for x in ratio if x[2] == c]), sum(1 for x in ratio if x[2] == c))
