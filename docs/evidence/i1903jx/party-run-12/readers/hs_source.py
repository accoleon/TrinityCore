"""Heroic Strikes and Slams by source: a hit with the warrior's own cast of the spell within 0.4 s before it is a press; the others
come with a Cleave (Fervor of Battle 202316). Reference, pool (ref_den.pkl of i1903jl) and party run 12 (r9.pkl)."""
import pickle, sys, bisect, collections as C
ref = [x for x in pickle.load(open(sys.argv[1], 'rb')) if x['spec'] == 'Warrior-Arms']
ours = [b for b in pickle.load(open(sys.argv[2], 'rb'))['bots'].values() if b['spec'] == 'Warrior-Arms']
def one(dmg, casts):
    c = C.defaultdict(list)
    for x in casts: c[x[1]].append(x[0])
    for v in c.values(): v.sort()
    near = lambda s, t, a=.4, b=.1: (lambda i: i > 0 and c[s][i-1] >= t - a)(bisect.bisect_right(c[s], t + b)) if c[s] else False
    n = C.Counter()
    for s, name in ((1269383, 'HS'), (1464, 'Slam')):
        last = -9
        for d in sorted(d for d in dmg if d[1] == s):
            if d[0] - last < .3: continue      # the second enemy of Sweeping Strikes
            last = d[0]
            n[name + (' pressed' if near(s, d[0]) else ' with Cleave' if near(845, d[0], .8) else ' other')] += 1
    n['uses'] = sum(len(c[s]) for s in (12294, 281000, 163201, 7384)); n['Cleave'] = len(c[845])
    return n
def show(name, rows):
    n = sum((one(d, [x for x in c if len(x) < 6 or x[5] == 'cast']) for d, c in rows), C.Counter())
    hs = sum(v for k, v in n.items() if k.startswith('HS'))
    print(name, len(rows), dict(sorted(n.items())), 'Heroic Strikes a use %.3f, pressed a use %.3f' % (hs / n['uses'], n['HS pressed'] / n['uses']))
show('ref24', [(x['dmg'], x['casts']) for x in ref if x['label'].startswith('Rq8v')])
show('pool', [(x['dmg'], x['casts']) for x in ref if not x['label'].startswith('Rq8v')])
show('party run 12', [(b['dmg'], [c[:5] for c in b['casts']]) for b in ours])
for lv, p in (('+20', 'v'), ('+24', 'w')):
    show('party run 12 ' + lv, [(b['dmg'], [c[:5] for c in b['casts']]) for b in ours if b['label'][-2] == p])
