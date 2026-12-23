"""feint.py LOGS.pkl OURS.pkl: how much of a boss ability's unreduced hit a Rogue takes with Feint standing and without, and each spec's hit with a buff against without."""
import sys, pickle, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb')); N = {1234681: 'Ravenous', 1235125: 'Hearty', 1234734: 'Supplies', 1234846: 'Spores', 1245593: 'Putrid'}
D = C.defaultdict(list); B = C.defaultdict(lambda: C.defaultdict(list))
for r in L:
    for e in r['taken']:
        if e['abilityGameID'] in N and e.get('unmitigatedAmount') and e['targetID'] in r['spec']:
            s = r['spec'][e['targetID']]; q = (e.get('amount', 0) + e.get('absorbed', 0)) / e['unmitigatedAmount']; bf = set(e.get('buffs', '').split('.'))
            if s in ('Subtlety', 'Outlaw'): D[N[e['abilityGameID']], s, '1966' in bf].append(q)
            if s not in ('Blood', 'Guardian', 'Brewmaster') and q > .02:
                for b in bf: B[s, N[e['abilityGameID']]][b].append(q)
                B[s, N[e['abilityGameID']]]['all'].append(q)
for k, v in sorted(D.items()): print('log', k, len(v), f'{S.median(v):.2f}')
def nm(b, r=L[0]): x = next((r['ab'][int(b)] for r in L if b.isdigit() and int(b) in r['ab']), b); return x if isinstance(x, str) else str(x)
for k, v in sorted(B.items()):
    a = S.median(v['all']); out = [(S.median(q) / a, nm(b), len(q)) for b, q in v.items() if b not in ('all', '') and 4 <= len(q) <= .7 * len(v['all'])]
    print(k, f"all {a:.2f} n {len(v['all'])} |", ' '.join(f'{n} {x:.2f}({c})' for x, n, c in sorted(out)[:7]))
import bisect
for p in O:
    if p['party'][0] == 'c': continue
    g = [g for g, v in p['mem'].items() if v[2] == 261][0]; up = [e[0] for e in p['ev'] if e[1] == g and e[3] == 'cast_verified' and e[6]['spell'] == 1966]
    for e in p['ev']:
        if e[1] == g and e[3] == 'taken' and e[6]['spell'] in N: D['ours ' + p['party'][0], N[e[6]['spell']], any(-.4 < e[0] - u < 5.6 for u in up)].append(e[6]['health_removed'] + e[6]['absorbed'])
for k, v in sorted(D.items(), key=str):
    if str(k[0]).startswith('ours'): print(k, len(v), f'{S.median(v):.0f}')
