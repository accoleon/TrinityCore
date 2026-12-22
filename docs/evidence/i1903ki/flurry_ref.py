"""Flurry Strikes in logged Shado-Pan Brewmasters: charges a swing gives, strikes and area waves for the charges spent, Wisdom of the Wall, damage over attack power.  usage: flurry_ref.py wcl-talents.json"""
import json, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); q = lambda v: [round(x, 3) for x in st.quantiles(v, n=10)] if len(v) > 3 else v
spent, wall, sw = C.defaultdict(C.Counter), C.Counter(), C.Counter(); K = C.defaultdict(list); first = []; wper = []; cap = 0
for r in o:
    if 450615 not in r['talents']: continue
    e = r['ev']; vers = 1 + r['ci']['versatilityDamageDone'] / 5400
    ap = sorted((x['timestamp'], x['attackPower']) for x in e['casts'] if x.get('attackPower')); at = [a[0] for a in ap]
    AP = lambda t: ap[max(0, bisect.bisect_right(at, t) - 1)][1]
    D = lambda i: [x for x in e['dmg'] if x['abilityGameID'] == i]
    for i in (450617, 451250, 325153, 388867, 1262765, 1262159, 121253, 1, 227291):
        for x in D(i):
            if x.get('unmitigatedAmount'): K[i, 'crit' if x.get('hitType') == 2 else 'hit'].append(x['unmitigatedAmount'] / AP(x['timestamp']) / vers)
    big = [x for x in D(1) if x.get('unmitigatedAmount', 0) > 6000]; stacks = 0; add = 0
    B = sorted([(x['timestamp'], 1, x) for x in e['buffs'] if x['abilityGameID'] == 451021] + [(x['timestamp'], 0, x) for x in big], key=lambda v: v[:2])
    val = 0; W = sorted({x['timestamp'] for x in D(451250)}); S = sorted(x['timestamp'] for x in D(450617))
    other = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 115181]; niu = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 132578]
    ks = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 121253]
    for t, k, x in B:
        if k == 0: val = min(30, val + (4 if x['hitType'] == 2 else 2)) if x['hitType'] in (1, 2) else val; continue
        if x['type'] == 'applybuffstack': sw[x['stack'] == val, x['stack'] - val] += 1; val = x['stack']
        elif x['type'] == 'removebuff':
            n = val; val = 0
            if any(abs(t - y) < n * 150 + 2600 for y in other): continue
            g = [y for y in S if 200 <= y - t <= 450 + n * 160]; w = [y for y in W if 200 <= y - t <= 450 + n * 160 + 150]
            nw = 1 if w else 0
            for a, b in zip(w, w[1:]): nw += b - a > 40
            spent[n][len(g), nw] += 1
            if g: first.append(g[0] - t)
    for t in other:
        if not any(0 <= t - y <= 25500 for y in niu) or any(-3000 < y - t < 2300 for y in ks): continue
        g = [y for y in S if 200 <= y - t <= 2300]; w = [y for y in W if 200 <= y - t <= 2300]; nw = 1 if w else 0
        for a, b in zip(w, w[1:]): nw += b - a > 40; wper.append(b - a)
        wall[len(g), nw] += 1
print('stack after a swing as 2 a hit, 4 a crit predicts', sw.most_common(8)); print('charges spent: (strikes, area waves)')
for n in sorted(spent): print(' ', n, spent[n].most_common(4))
print('Breath of Fire with Niuzao, alone: (strikes, waves)', wall.most_common(8), 'ms between waves', q(wper)); print('ms from Keg Smash to the first strike', q(first))
for k in sorted(K): print(k, len(K[k]), 'damage before mitigation over attack power x versatility', q(K[k]))
