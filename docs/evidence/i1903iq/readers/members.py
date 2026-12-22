"""members.py ALL.pkl: every bellow of The Hoardmonger and every member alive at it: Toxic Spores 1234846 ticking on it at the hit (and seconds left), its health just before and the lowest within 8 s after, its death within 8 s,
with its own defensives standing and a raid cooldown apart; then who steps when. Associations in recorded pulls."""
import pickle, sys, statistics as st, collections as C
from math import comb
P = pickle.load(open(sys.argv[1], 'rb')) if __name__ == '__main__' else []; ROLES = ('Tank', 'Healer', 'Arms', 'Outlaw', 'Feral'); med = lambda v: st.median(v) if v else float('nan')
LAST = {'Astral': 12, 'DbtS': 8, 'Feint': 6, 'Barkskin': 12, 'SurvInst': 6, 'Bear': 3, 'FortBrew': 15, 'Vessel': 10, 'DefStance': 6}
def records(P):
    R = []
    for i, p in enumerate(P):
        for b in p['bel']:
            n = round((b - 9) / 40.1) + 1; raid = [r for t, _, r in p['raid'] if r != 'Ascendance' and b - 9 <= t <= b + 1.5]
            for s in p['M']:
                hit = next((e for e in p['taken'] if e[1] == s and e[2] in (1234681, 1235125) and e[7] == 'spell' and b - .1 <= e[0] < b + 1.5), None)
                if hit is None: continue
                t = hit[0]; own = {k for x, m, k in p['own'] if m == s and k in LAST and t - LAST[k] < x <= t + .05}
                sp = [e for e in p['spores'] if e[0] == s and e[1] <= t and (e[2] or e[1] + 12) > t]
                late = [e for e in p['taken'] if e[1] == s and t < e[0] <= t + 8]
                R.append(dict(pull=i, lab=p['lab'], nth=p['nth'], n=n, s=s, t=t, stacks=len(sp), left=max((e[1] + 12 - t for e in sp), default=0), own=own, raid=raid, hp=hit[6] + hit[4], hit=hit[4], orig=hit[3], low=min([hit[6]] + [e[6] for e in late]),
                    after=sum(e[4] for e in late if e[2] == 1234846), burn=sum(e[4] for e in late if e[2] in (1234681, 1235125)), other=sum(e[4] for e in late if e[2] not in (1234846, 1234681, 1235125)), died=any(m == s and t - .3 <= x <= t + 8 for x, m in p['died'])))
    return R
def fisher(a, n, b, m):
    k = a + b; p = lambda x: comb(n, x) * comb(m, k - x) / comb(n + m, k) if 0 <= k - x <= m and x <= n else 0
    return sum(p(x) for x in range(0, min(n, k) + 1) if p(x) <= p(a) * (1 + 1e-9))
f = lambda v: f"{sum(r['died'] for r in v):2d} of {len(v):3d}"
def row(name, V):
    a = [r for r in V if r['stacks']]; b = [r for r in V if not r['stacks']]
    if not a or not b: return f'  {name:32s} with {f(a)} | without {f(b)}'
    return f"  {name:32s} with {f(a)} | without {f(b)} | p {fisher(sum(r['died'] for r in a), len(a), sum(r['died'] for r in b), len(b)):.3f} | health before {med([r['hp'] for r in a]):.2f} {med([r['hp'] for r in b]):.2f} | lowest after {med([r['low'] for r in a]):.2f} {med([r['low'] for r in b]):.2f} | spores after the hit {med([r['after'] for r in a]):.2f}"
if __name__ == '__main__':
    R = records(P); print(len(R), 'members at', len({(r['pull'], r['n']) for r in R}), 'bellows;', sum(r['died'] for r in R), 'deaths within 8 s')
    print('\n1. dead within 8 s, with and without Toxic Spores at the hit; health before and lowest after, with and without (share of the maximum, medians)')
    for s in ROLES: print(row(s + ', every bellow', [r for r in R if r['s'] == s]))
    for s in ROLES: print(row(s + ', bellow 6', [r for r in R if r['s'] == s and r['n'] == 6]))
    for s in ROLES: print(row(s + ', bellows 4 to 7', [r for r in R if r['s'] == s and 4 <= r['n'] <= 7]))
    print('\n2. the same by what protects it: neither / its own only / raid cooldown only / both')
    for s in ROLES:
        V = [r for r in R if r['s'] == s and r['n'] > 1]
        for n, g in (('neither', lambda r: not r['own'] and not r['raid']), ('own', lambda r: r['own'] and not r['raid']), ('raid', lambda r: not r['own'] and r['raid']), ('both', lambda r: r['own'] and r['raid'])): print(row(f'{s}, {n}', [r for r in V if g(r)]))
    print('\n3. by bellow: members carrying spores into it, of those alive; deaths with / without')
    for n in range(1, 9):
        V = [r for r in R if r['n'] == n]
        if V: print(f'  {n}: ' + ', '.join(f"{s} {sum(r['stacks'] > 0 for r in V if r['s'] == s)}/{sum(r['s'] == s for r in V)}" for s in ROLES) + f" | {f([r for r in V if r['stacks']])} against {f([r for r in V if not r['stacks']])}")
    print('\n4. stacks at the hit, bellows 2 and later: deaths')
    for s in ROLES: print(f'  {s}: ' + ', '.join(f"{k}: {f([r for r in R if r['s'] == s and r['n'] > 1 and min(r['stacks'], 3) == k])}" for k in range(4)))
    print('\n5. seconds of spores left at the hit: deaths, bellows 2 and later, all but the tank'); D = [r for r in R if r['s'] != 'Tank' and r['n'] > 1]
    print('  ' + ', '.join(f"{a}-{b} s: {f([r for r in D if a < r['left'] <= b])}" for a, b in ((0, 2), (2, 4), (4, 6), (6, 8), (8, 12))))
    print('\n6. what the hit and the 8 s after take, medians of the maximum health, bellows 2 and later: hit, its burn, spores (if any), other; unmitigated hit')
    for s in ROLES: V = [r for r in R if r['s'] == s and r['n'] > 1]; print(f"  {s}: {med([r['hit'] for r in V]):.2f}, {med([r['burn'] for r in V]):.2f}, {med([r['after'] for r in V if r['stacks']]):.2f}, {med([r['other'] for r in V]):.2f}; {med([r['orig'] for r in V]):.2f}")
    print('\n7. when: mushrooms in the 20 s before a bellow by their age when stepped on, whether the spores are over (or dispelled) by the hit; the first order')
    G = C.defaultdict(list)
    for p in P:
        for m in p['mush'].values():
            b = next((b for b in p['bel'] if b > m['grown']), None)
            if b and b - m['grown'] < 19 and m['at']: G[m['by']].append((b - m['grown'], m['at'] - m['grown'], m['orders'][0][0] - m['grown'], any(e[0] == m['by'] and abs(e[1] - m['at']) < .1 and (e[2] or e[1] + 12) > b for e in p['spores'])))
    for s in ROLES: v = G[s]; print(f"  {s}: {len(v)} steps, {sum(x[3] for x in v)} carried into the hit; ordered {med([x[2] for x in v]):.1f} s and stepped on {med([x[1] for x in v]):.1f} s after it grew")
    A = [x for v in G.values() for x in v]
    for lo, hi in ((17, 19), (16, 17), (15, 16), (14, 15), (13, 14), (12, 13)): v = [x for x in A if lo <= x[0] < hi]; print(f"  grown {lo}-{hi} s before the hit: {len(v)}, carried {sum(x[3] for x in v)}, stepped on in time to end before it {sum(x[1] <= x[0] - 12 for x in v)}, ordered at {med([x[2] for x in v]):.1f}, stepped at {med([x[1] for x in v]):.1f}")
