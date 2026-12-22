"""Targets, hits a cast, tick period and span of every creature spell; health; running speed; which controls land on each creature in retail.
Usage: traits.py RETAIL.json OURS.json"""
import collections as C, json, math, statistics as st, sys, casts_lib as L
R, O = (json.load(open(f)) for f in sys.argv[1:3])
lvl = lambda k: 1 + round((1.07 ** (min(k, 10) - 1) * 1.1 ** max(k - 10, 0) - 1) * 100) / 100
CC = {118905: 'Capacitor Totem', 119381: 'Leg Sweep', 132168: 'Shockwave', 132169: 'Storm Bolt', 408: 'Kidney Shot', 1833: 'Cheap Shot', 179057: 'Chaos Nova', 853: 'Hammer of Justice', 5211: 'Mighty Bash', 163505: 'Rake stun', 203123: 'Maim', 207171: 'Remorseless Winter stun', 221562: 'Asphyxiate', 91800: 'Gnaw', 30283: 'Shadowfury', 77505: 'Earthquake',
      99: 'Incapacitating Roar', 2094: 'Blind', 6770: 'Sap', 1776: 'Gouge', 115078: 'Paralysis', 118: 'Polymorph', 51514: 'Hex', 217832: 'Imprison', 339: 'Entangling Roots', 102359: 'Mass Entanglement', 122: 'Frost Nova', 8122: 'Psychic Scream', 5246: 'Intimidating Shout', 207685: 'Sigil of Misery', 31661: "Dragon's Breath", 105421: 'Blinding Light', 20066: 'Repentance', 204490: 'Sigil of Silence', 81261: 'Solar Beam', 1330: 'Garrote silence', 15487: 'Silence', 47476: 'Strangulate',
      61391: 'Typhoon', 132469: 'Typhoon', 51490: 'Thunderstorm', 202138: 'Sigil of Chains', 116844: 'Ring of Peace', 118345: 'Pulverize', 385954: 'Shield Charge', 20549: 'War Stomp', 255723: 'Bull Rush', 107079: 'Quaking Palm', 197214: 'Sundering', 1234195: '?', 200166: 'Metamorphosis stun', 211881: 'Fel Eruption', 408544: '?', 372245: 'Terror of the Skies', 357214: 'Wing Buffet', 368970: 'Tail Swipe'}
def spells(D, ours):
    n, tank, cl, per, span, size = C.Counter(), C.Counter(), C.defaultdict(list), C.defaultdict(list), C.defaultdict(list), C.defaultdict(list)
    for x in D['units']:
        if x['entry'] not in L.NAME: continue
        T = D['runs'][x['run']]['tank']; by = C.defaultdict(list)
        for h in x['hits']:
            if h[1] == 1: continue
            by[h[1], h[2]].append(h)
        for k, v in by.items():
            v.sort(key=lambda h: h[0]); key = (x['entry'], *k); n[key] += len(v); tank[key] += sum(h[3] == T for h in v)
            i = 0
            while i < len(v):
                j = i
                while j < len(v) and v[j][0] - v[i][0] < .35: j += 1
                cl[key].append(len({h[3] for h in v[i:j]})); i = j
            bt = C.defaultdict(list)
            for h in v: bt[h[3]].append(h[0])
            for t in bt.values():
                s = t[0]; p = t[0]
                for a in t[1:]:
                    if a - p < 3.2: per[key].append(a - p)
                    else: span[key].append(p - s); s = a
                    p = a
                span[key].append(p - s)
    return n, tank, cl, per, span
A, B = spells(R, False), spells(O, True)
print('| creature | spell | hit or tick | hits retail / ours | share at the tank | players hit together, mean | time between hits on one player | span of a run of hits on one player, median (p90) |\n|---|---|---|---|---|---|---|---|')
for k in sorted(set(A[0]) | set(B[0])):
    if A[0][k] < 10 and B[0][k] < 10: continue
    f = lambda X: (f'{X[1][k]/X[0][k]:.2f}', f'{st.mean(X[2][k]):.2f}', f'{L.q(X[3][k],.5):.2f}' if X[3][k] else '-', f'{L.q(X[4][k],.5):.1f} ({L.q(X[4][k],.9):.1f})') if X[0][k] else ('-',) * 4
    a, b = f(A), f(B); print(f'| {L.NAME[k[0]]} | {k[1]} | {"tick" if k[2] else "hit"} | {A[0][k]} / {B[0][k]} | ' + ' | '.join(f'{p} / {q}' for p, q in zip(a, b)) + ' |')
print('\n| creature | retail health at +1 before Fortified (p10-p90) n |\n|---|---|')
hp = C.defaultdict(list); sp = C.defaultdict(list); cc = C.defaultdict(C.Counter)
for x in R['units']:
    if x['entry'] not in L.NAME or x['level'] < 10: continue
    if x['maxhp']: hp[x['entry']].append(x['maxhp'] / lvl(x['level']) / 1.2)
    P = x['pos']
    for a, b in zip(P, P[1:]):
        d = b[0] - a[0]
        if .5 <= d < 1.5: sp[x['entry']].append(math.dist(a[1:3], b[1:3]) / d)
    for t, s in x['cc']:
        if s in CC: cc[x['entry']][CC[s]] += 1
for e in L.NAME: print(f'| {L.NAME[e]} {e} | {L.show([v/1e6 for v in hp[e]])} M | speed p90 {L.q(sp[e],.9) if sp[e] else 0:.1f} p95 {L.q(sp[e],.95) if sp[e] else 0:.1f} p97 {L.q(sp[e],.97) if sp[e] else 0:.1f} p99 {L.q(sp[e],.99) if sp[e] else 0:.1f} n{len(sp[e])}; of moves over 5: {L.show([v for v in sp[e] if 5<v<14])} | {dict(cc[e].most_common(9))}')
