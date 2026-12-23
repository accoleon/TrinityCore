"""logbellow.py LOGS.pkl [RUN]: seconds round each bellow in a logged run: the healer's casts, and for each member what struck it (percent of maximum) and what healed it."""
import sys, pickle, collections as C
L = pickle.load(open(sys.argv[1], 'rb')); A = float(sys.argv[3]) if len(sys.argv) > 3 else 4; B = float(sys.argv[4]) if len(sys.argv) > 4 else 11
for r in L:
    if len(sys.argv) > 2 and sys.argv[2] and r['run'] != sys.argv[2]: continue
    ab = r['ab']; nm = lambda i: (ab.get(i) or str(i)) if isinstance(ab.get(i), (str, type(None))) else ab[i].get('name', str(i))
    mx = {}; hp = C.defaultdict(list)
    for k in ('cast', 'heal'):
        for e in r[k]:
            if e.get('maxHitPoints') and e.get('resourceActor') in (1, 2):
                g = e['sourceID'] if e['resourceActor'] == 1 else e.get('targetID')
                if g in r['spec']: mx[g] = e['maxHitPoints']; hp[g].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints']))
    healer = [g for g, s in r['spec'].items() if s in ('Holy', 'Restoration')][0]
    for v in hp.values(): v.sort()
    for b in [e['t'] for e in r['bcast'] if e['abilityGameID'] in (1235125, 1234681) and e['type'] == 'cast']:
        print(f"\n== {r['run']} bellow at {b:.1f}")
        print('  healer casts:', ' '.join(f"{e['t']-b:+.1f}:{nm(e['abilityGameID'])}>{r['spec'].get(e.get('targetID'), '-')[:4]}" for e in r['cast'] if e['sourceID'] == healer and e['type'] == 'cast' and b - A <= e['t'] <= b + B))
        for g, s in sorted(r['spec'].items(), key=lambda x: x[1]):
            t = [f"{e['t']-b:+.1f}:-{100*(e.get('amount',0))/mx[g]:.0f}" + (f"(a{100*e['absorbed']/mx[g]:.0f})" if e.get('absorbed') else '') for e in r['taken'] if e['targetID'] == g and b - A <= e['t'] <= b + B and (e.get('amount', 0) + e.get('absorbed', 0)) > .02 * mx[g]]
            h = C.Counter()
            for e in r['heal']:
                if e['targetID'] == g and b - .2 <= e['t'] <= b + B and e['type'] == 'heal': h[(r['spec'].get(e['sourceID'], '?')[:4], nm(e['abilityGameID']))] += 100 * e['amount'] / mx[g]
            p = [f'{x-b:+.1f}:{v:.0f}' for i, (x, v) in enumerate(hp[g]) if b - A <= x <= b + B]
            print(f"  {s[:6]:6} hits {' '.join(t)}\n         hp {' '.join(p[::max(len(p)//14,1)])}\n         heals {' '.join(f'{k[0]}/{k[1]} {v:.0f}' for k, v in h.most_common(7))}")
