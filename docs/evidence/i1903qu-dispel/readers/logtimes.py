#!/usr/bin/env python3
"""logtimes.py LOGS.json - the +20 logs: for each dispellable aura on a member the seconds from its start to the dispel (median, 90th percentile), who
dispelled it, how it ended otherwise, and the healer's casts between start and dispel."""
import collections, json, statistics as st, sys
AURAS = {1239860: 'Cryo Surge', 1234846: 'Toxic Spores', 1235549: 'Glacial Torment'}
def p90(L): return sorted(L)[min(len(L)-1, int(.9*len(L)))]
D = collections.defaultdict(list); E = collections.Counter(); W = collections.defaultdict(collections.Counter); B = collections.defaultdict(collections.Counter)
for run, r in json.load(open(sys.argv[1])).items():
    if r['level'] != 20: continue
    T = lambda e: (e['timestamp']-r['t0'])/1000
    A = {a['id']: a for a in r['meta']['masterData']['actors']}
    pd = r['meta']['playerDetails']; pd = pd.get('data', pd); pd = pd.get('playerDetails', pd)
    who = {p['id']: (ro[:-1] if ro != 'dps' else ro)+' '+A[p['id']]['subType'] for ro, L in pd.items() for p in L}
    healer = next(i for i, n in who.items() if n.startswith('healer'))
    name = lambda i: who.get(i) or 'pet of '+who.get((A.get(i) or {}).get('petOwner'), '?')
    heal = [(T(e), e['abilityGameID']) for e in r['casts'] if e['sourceID'] == healer and e['type'] == 'cast']
    op = {}
    for e in sorted(r['debuffs'], key=T):
        a = e['abilityGameID']
        if a not in AURAS or e['targetID'] not in who: continue
        k = (a, e['targetID'], e.get('sourceID'), e.get('sourceInstance', 1))
        if e['type'] == 'applydebuff': op[k] = T(e)
        elif e['type'] == 'removedebuff' and k in op:
            s, t = op.pop(k), T(e)
            by = next((x for x in r['dispels'] if x.get('extraAbilityGameID') == a and x['targetID'] == e['targetID'] and abs(T(x)-t) < .3), None)
            if not by: E[a] += 1; continue
            D[a].append(t-s); W[a][name(by['sourceID'])] += 1
            B[a][sum(s <= x < t-.05 for x, _ in heal)] += 1
for a, n in AURAS.items():
    L = D[a]
    if L: print(f"{n} {a}: {len(L)} dispelled, median {st.median(L):.2f} s, 90th percentile {p90(L):.2f} s, over 4 s {sum(x > 4 for x in L)}; ended otherwise {E[a]}\n   by {dict(W[a].most_common())}\n   casts of the healer between: {dict(sorted(B[a].items()))}")
