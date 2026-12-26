#!/usr/bin/env python3
"""size.py LOGS.json DB:RUN ... - a hit's size before the member's own mitigation, by spec; neighbour hits inside the true 4 yd by the aura's age; defensives pressed before the cast."""
import sys, json, sqlite3, collections, statistics as st
from surge import logs, ours, D
raw = json.load(open(sys.argv[1])); v = D(list); a = D(list); pre = collections.Counter()
for k in logs(sys.argv[1]):
    r = raw[k['name'][4:]]; pd = r['meta']['playerDetails']; pd = pd.get('data', pd); pd = pd.get('playerDetails', pd)
    sp = {p['id']: p['type'][:7]+'-'+p['specs'][0]['spec'] if isinstance(p['specs'][0], dict) else p['type'][:7]+'-'+p['specs'][0] for L in pd.values() for p in L}
    for e in r['taken']:
        if e.get('abilityGameID') == 1239871: v[r['level'], 'all'].append(e.get('unmitigatedAmount', 0)); a[sp.get(e['targetID'])].append((e.get('amount', 0)+e.get('absorbed', 0))/1000)
    C = [((e['timestamp']-r['t0'])/1000, e['sourceID']) for e in r['casts'] if e.get('type') == 'cast' and e['abilityGameID'] in DEF] if (DEF := {118038, 184364, 1966, 5277, 31224, 498, 642, 108271, 19236, 586, 47585, 45438, 342245, 414658, 235450, 198589, 104773, 108416, 6789, 48707, 48792, 61336, 22812, 33206, 47788, 5384, 186265, 264735, 212800, 403876, 23920, 190456, 97462}) else []
    for t, i, q in k['casts']:
        for lab, lo, hi in (('-20..-10', -20, -10), ('-3..0', -3, 0), ('0..3', 0, 3), ('3..6', 3, 6)): pre[lab] += sum(lo <= x-t < hi and p == q for x, p in C)
        pre['casts'] += 1
print('logs unmitigated', {k: (len(x), collections.Counter(round(y/1000) for y in x).most_common(4)) for k, x in v.items()}); print('logs after mitigation, thousand', {k: (len(x), round(st.median(x))) for k, x in a.items()})
print('logs: defensives of the target per window before and after the cast', dict(pre))
for arg in sys.argv[2:]:
    p, run = arg.split(':'); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    o = collections.Counter(round(x/1000) for x, in c.execute('select original from damage_taken where run_id=? and spell=1239871', (run,)))
    b = D(list)
    for sp, h, ab in c.execute('select m.spec,d.damage,d.absorbed from damage_taken d join keystone_run k on k.run_id=d.run_id and k.instance_id=d.instance_id join keystone_member m on m.keystone_run=k.id and m.guid=d.guid where d.run_id=? and d.spell=1239871', (run,)): b[sp].append(h/1000)
    N = D(int); act = D(int); far = 0
    for (i, s), k in zip(c.execute('select instance_id,started_ms from keystone_run where run_id=? order by id', (run,)).fetchall(), ours(arg)):
        for x in k['auras']:
            for z in range(10): act[z] += x[1]-x[0] >= z-.1
        L = c.execute('select t,guid,source,x,y from damage_taken where run_id=? and instance_id=? and spell=1239871', (run, i)).fetchall()
        for t, g, src, x, y in L:
            for z in k['auras']:
                if z[3] == src and z[2] != g and z[0]-.1 <= (t-s)/1000 <= z[1]+.1:
                    q = next((w for w in L if w[1] == z[2] and w[2] == src and abs(w[0]-t) < 60), None)
                    if q and ((x-q[3])**2+(y-q[4])**2)**.5 <= 410: N[round((t-s)/1000-z[0])] += 1
    print(arg.split('/')[-1], 'original, thousand', o.most_common(3), 'damage by spec', {q: round(st.median(w)) for q, w in b.items()}, 'neighbour hits in 4 yd by age', [f'{N[z]/max(1, act[z]):.2f}' for z in range(8)])
