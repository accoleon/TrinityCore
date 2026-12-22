"""healing.py PULLS.pkl: healing received (effective and absorbed, by the healer and by others), in the 10 s after each bellow and the throws and lasting damage in them; healer mana."""
import sys; from common import *
R = C.defaultdict(list)
for P in load(sys.argv[1]):
    for b in bellows(P):
        if b['dead_before'] or len(b['m']) < 5 or any(z == 'Resto' and x < b['t'] + 10 for x, z, _ in P['died']): continue
        t = b['t']; mx = st.mean(m['max'] for m in b['m'].values()); H = [e for e in P['heal'] if t - .3 <= e[0] <= t + 10]; pre = [e for e in P['heal'] if t - 10 <= e[0] < t - .3]
        by = C.Counter()
        for e in H: by[(e[1] == 'Resto')] += e[3]
        n = sum(1 for e in H if e[1] == 'Resto' and e[3] + e[4] > 20000)
        R[b['n'], bool(b['raid'])].append((by[True] / mx, by[False] / mx, sum(e[4] for e in H if e[1] == 'Resto') / mx, n, sum(e[3] for e in pre if e[1] == 'Resto') / mx, sum(m['other'] for s, m in b['m'].items() if s != 'Brew'), sum(m['bellow'] for m in b['m'].values()), sum(m['died'] for m in b['m'].values())))
print('party, in units of one member\'s maximum health, median; healer alive through the 10 s and nobody dead before')
print(' n raid pulls | healer heals, others heal, healer overheals, healer heal events | healer heals 10 s before | other damage non-tank, bellow damage | mean deaths')
for k in sorted(R):
    v = R[k]; print(k[0], 'yes' if k[1] else 'no ', f'{len(v):3} |', ' '.join(f'{st.median(x):6.2f}' for x in list(zip(*v))[:7]), f'| {st.mean(x[7] for x in v):.2f}')
print('\nhealer mana percent at its death, by time:', sorted((round(x), round(m)) for P in load(sys.argv[1]) for x, s, m in P['died'] if s == 'Resto' and m is not None))
