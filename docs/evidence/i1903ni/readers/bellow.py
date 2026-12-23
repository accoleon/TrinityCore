"""bellow.py LOGS.pkl OURS.pkl: a bellow's first strike and its ticks per member: taken and absorbed as % of maximum health; the defensives standing in the logs (buff ids)."""
import sys, pickle, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb'))
SP = {250: 'Blood', 65: 'Holy', 261: 'Subtlety', 71: 'Arms', 262: 'Elemental', 268: 'Brewmaster', 264: 'Restoration', 103: 'Feral', 260: 'Outlaw'}
for sp in (1235125, 1234681):
    print('spell', sp)
    for r in L[:8]:
        mx = {}
        for k in ('cast', 'heal'):
            for e in r[k]:
                if e.get('maxHitPoints') and e.get('resourceActor') == 1 and e['sourceID'] in r['spec']: mx[e['sourceID']] = e['maxHitPoints']
        cs = [e['t'] for e in r['bcast'] if e['abilityGameID'] == sp and e['type'] == 'cast']
        for g, s in sorted(r['spec'].items(), key=lambda x: x[1]):
            first, tick = [], []
            for c in cs:
                h = [e for e in r['taken'] if e['abilityGameID'] == sp and e['targetID'] == g and c - .3 <= e['t'] <= c + 12]
                for e in h:
                    v = 100 * (e.get('amount', 0) + e.get('absorbed', 0)) / mx.get(g, 1e6)
                    (tick if e.get('tick') else first).append((v, e.get('unmitigatedAmount', 0), e.get('hitType')))
            if first or tick: print(f"  {r['run'][-3:]} {s:11} max {mx.get(g,0)/1e6:.2f}M first " + ' '.join(f'{v:.0f}({u/1000:.0f}k)' for v, u, _ in first) + f' | tick med {S.median(v for v,_,_ in tick) if tick else 0:.1f}% raw {S.median(u for _,u,_ in tick) if tick else 0:.0f} n {len(tick)}')
    for p in O:
        if p['party'][0] != 'b': continue
        for g, v in p['mem'].items():
            first, tick = [], []
            for e in p['ev']:
                if e[1] == g and e[3] == 'taken' and e[6]['spell'] == sp and e[6].get('source_entry') == 241812:
                    d = e[6]; (tick if d['kind'] == 'periodic' else first).append((100 * (d['health_removed'] + d['absorbed'] - d.get('own_absorbed', 0) * 0) / d['max_hp'], d['original'], d['max_hp']))
            if first: print(f"  {p['party']}{p['enc']:<3} {SP[v[2]]:11} max {first[0][2]/1e6:.2f}M first " + ' '.join(f'{a:.0f}({u/1000:.0f}k)' for a, u, _ in first) + f' | tick med {S.median(a for a,_,_ in tick) if tick else 0:.1f}% raw {S.median(u for _,u,_ in tick) if tick else 0:.0f} n {len(tick)}')
