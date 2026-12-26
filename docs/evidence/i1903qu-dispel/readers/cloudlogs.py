#!/usr/bin/env python3
"""cloudlogs.py LOGS.json - who stands in the Winter Squall's cloud. Its targeting aura 1309951 is not in a combat log; the damage aura 1309964 comes
from the same areatrigger, so a member that has it is inside. Per key: each member's stay beside the Squall's fight, how long healer and another member
were on two sides, the distance to the Squall at every hit, and the Cryo Surges on a member of the other side than the healer."""
import json, sys, collections, statistics as st
IN, CLOUD, SURGE, SQUALL = 1309964, 1309947, 1239860, 250478
split_all = []
for run, r in json.load(open(sys.argv[1])).items():
    T = lambda e: (e['timestamp']-r['t0'])/1000
    A = {a['id']: a for a in r['meta']['masterData']['actors']}
    pd = r['meta']['playerDetails']; pd = pd.get('data', pd); pd = pd.get('playerDetails', pd)
    who = {p['id']: (ro[:-1] if ro != 'dps' else ro)+' '+A[p['id']]['subType'] for ro, L in pd.items() for p in L}
    healer = next(i for i, n in who.items() if n.startswith('healer'))
    fight = [T(e) for e in r['ebuffs'] if e['abilityGameID'] == CLOUD]
    iv = collections.defaultdict(list); op = {}
    for e in sorted(r['debuffs'], key=T):
        if e['abilityGameID'] != IN: continue
        if e['type'] == 'applydebuff': op[e['targetID']] = T(e)
        elif e['type'] == 'removedebuff' and e['targetID'] in op: iv[e['targetID']].append((op.pop(e['targetID']), T(e)))
    inside = lambda m, t: any(a <= t <= b for a, b in iv[m])
    print(f"== {run} +{r['level']}: the Squall fought {fight[0]:.0f} to {fight[-1]:.0f} s")
    for m, n in sorted(who.items(), key=lambda x: x[1]): print(f"   {n:20s}", ' '.join(f'{a:.1f}-{b:.1f}' for a, b in iv[m]), f"inside {sum(b-a for a, b in iv[m]):.0f} s")
    steps = [fight[0]+.1*i for i in range(int((fight[-1]-fight[0])*10))]
    for m, n in who.items():
        if m != healer:
            s = sum(inside(m, t) != inside(healer, t) for t in steps)/10; split_all.append(s); print(f'   healer and {n} on two sides {s:.1f} s of {len(steps)/10:.0f}')
    op = {}; dp = [(e['targetID'], T(e)) for e in r['dispels'] if e.get('extraAbilityGameID') == SURGE]
    for e in sorted(r['debuffs'], key=T):
        if e['abilityGameID'] != SURGE: continue
        k = (e['targetID'], e.get('sourceInstance', 1))
        if e['type'] == 'applydebuff': op[k] = T(e)
        elif e['type'] == 'removedebuff' and k in op:
            a, b = op.pop(k), T(e)
            if b >= fight[0] and a <= fight[-1]:
                print(f"   surge {a:.1f} s on {who.get(k[0])}: stood {b-a:.1f} s, {'dispelled' if any(x == k[0] and abs(t-b) < .3 for x, t in dp) else 'ended'}, bearer {'in' if inside(k[0], a) else 'out'}, healer {'in' if inside(healer, a) else 'out'} at its start; at its end {'in' if inside(k[0], b-.05) else 'out'}/{'in' if inside(healer, b-.05) else 'out'}")
print('healer and another member on two sides, s a pair: median %.1f, max %.1f of %d pairs' % (st.median(split_all), max(split_all), len(split_all)))
