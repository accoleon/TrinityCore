"""window.py EXT.pkl ITEMS.pkl: member-started trash fights of each party's whole window, by cause (i1903hk's classes: a walk = the member stood within the
creature's aggro radius + 1.5 yd and no damage row came first; area = a damage row preceded it)."""
import sys, math, pickle, collections as C
a, items = sys.argv[1], pickle.load(open(sys.argv[2], 'rb')); sys.argv = ['x', a]
exec(open('rank2.py').read().split("print(len(gr)")[0])
CR = {245855:2,241874:2.4,241876:2.1,241808:3.2,241809:2.9,241816:2.4,241813:1.15,241814:1.3,241911:3}
tot = C.Counter(); sp = C.Counter(); dth = C.Counter(); per = C.Counter(); spell = C.Counter()
for g in out:
    s = g['s']
    if s not in items or (g['tt'] - K[s]) / 1000 > items[s]['end']: continue
    v = N[g['v']]; mp = pos(v, g['tt']) or (0, 0); p = g['pre'][:1]
    near = min((math.hypot(mp[0] - q['x'], mp[1] - q['y']) - (6.5 + CR.get(q['entry'], 2)) for _, q in g['c'] if q['victim'] == g['v']), default=99)
    how = 'walk' if near <= 1.5 and not p else 'area' if p and near > 1.5 else 'walk_and_damage' if p else 'far'
    tot[how] += 1; dth[how] += g['deaths']; per[s] += 1; sp[g['d']['spawn_id'], how] += 1
    if p: spell[p[0][3].get('spell')] += 1
print(dict(tot), 'deaths within 60 s of them', dict(dth), 'per party', dict(sorted(per.items())))
print('first damage spell', spell.most_common(8)); print('spawns', sp.most_common(10))
for g in out:
    s = g['s']
    if s in items and (g['tt'] - K[s]) / 1000 <= items[s]['end'] and g['deaths'] >= 2:
        print('  %s %4.0f %-12s %s:%d deaths60=%d first=%s' % (s, (g['tt'] - K[s]) / 1000, g['v'][:-2], g['d']['name'], g['d']['spawn_id'], g['deaths'], [p[3].get('spell') for p in g['pre'][:1]]))
w = C.Counter()
for g in out:
    s = g['s']
    if s in items and (g['tt'] - K[s]) / 1000 <= items[s]['end']:
        v = N[g['v']]; mp = pos(v, g['tt']) or (0, 0)
        near = min((math.hypot(mp[0] - q['x'], mp[1] - q['y']) - (6.5 + CR.get(q['entry'], 2)) for _, q in g['c'] if q['victim'] == g['v']), default=99)
        if near <= 1.5: w[g['d']['spawn_id'], 'with damage' if g['pre'][:1] else 'walk'] += 1
print('walk starts by spawn', sorted(w.items()))
