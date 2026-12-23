"""logit.py LOGS.pkl OURS.pkl: whom a healer's targeted heals go to. A conditional logit of the target on each member's missing health (percent, now) and its role;
the role's weight in points of missing health = its coefficient over the health's."""
import sys, pickle, collections as C, bisect, math
import numpy as np
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb'))
def fit(X):
    b = np.zeros(X[0][0].shape[1])
    for _ in range(60):
        g = np.zeros_like(b); H = np.eye(len(b)) * 1e-6
        for M, k in X:
            u = M @ b; p = np.exp(u - u.max()); p /= p.sum(); m = p @ M; g += M[k] - m; H += (M * p[:, None]).T @ M - np.outer(m, m)
        s = np.linalg.solve(H, g); b += s
        if abs(s).max() < 1e-6: break
    return b, np.sqrt(np.diag(np.linalg.inv(H)))
def report(tag, X):
    b, se = fit(X); print(f'{tag}: heals {len(X)}, per 10 points of missing health {10*b[0]:.2f} (se {10*se[0]:.2f}); a tank counts {b[1]/b[0]:+.0f} points, the healer itself {b[2]/b[0]:+.0f} points')
def rows(casts, hp, tank, healer, members):
    X = []
    for t, tgt in casts:
        M, k = [], None
        for g in members:
            i = bisect.bisect_right(hp[g], (t, 999)) - 1
            if i < 0 or t - hp[g][i][0] > 3: continue
            if g == tgt: k = len(M)
            M.append([100 - min(hp[g][i][1], 100), g == tank, g == healer])
        if k is not None and len(M) >= 4: X.append((np.array(M, float), k))
    return X
A = []; H = []; OT = []
for r in L:
    hp = C.defaultdict(list); tank = [g for g, s in r['spec'].items() if s in ('Guardian', 'Brewmaster')] or [g for g, s in r['spec'].items() if s == 'Blood']; heal = [g for g, s in r['spec'].items() if s in ('Holy', 'Restoration')][0]
    for k in ('cast', 'heal'):
        for e in r[k]:
            if e.get('maxHitPoints') and e.get('resourceActor') in (1, 2):
                g = e['sourceID'] if e['resourceActor'] == 1 else e.get('targetID'); hp[g].append((e['t'], 100 * e['hitPoints'] / e['maxHitPoints']))
    for v in hp.values(): v.sort()
    nm = lambda i: r['ab'].get(i) if isinstance(r['ab'].get(i), str) else (r['ab'].get(i) or {}).get('name', '')
    names = ('Flash of Light', 'Holy Light', 'Word of Glory', 'Regrowth', 'Swiftmend', 'Healing Wave', 'Riptide', 'Healing Surge', 'Unleash Life', 'Lifebloom', 'Rejuvenation')
    c = [(e['t'] - .05, e['targetID']) for e in r['cast'] if e['sourceID'] == heal and e['type'] == 'cast' and nm(e['abilityGameID']) in names and e.get('targetID') in r['spec']]
    X = rows(c, hp, tank[0], heal, r['spec']); print(r['run'], len(X), C.Counter(nm(e['abilityGameID']) for e in r['cast'] if e['sourceID'] == heal and e['type'] == 'cast').most_common(8))
    if len(X) > 15: A += X; (H if r['spec'][heal] == 'Holy' else OT).extend(X)
report('logs, every healer', A); report('logs, Holy Paladin', H); report('logs, Restoration', OT)
X = []
for p in O:
    hp = C.defaultdict(list); tank = [g for g, v in p['mem'].items() if v[1] == 'tank'][0]; heal = [g for g, v in p['mem'].items() if v[1] == 'healer'][0]; ng = {n: g for g, n in p['names'].items()}
    for e in p['ev']:
        if e[1] == heal and e[3] == 'projection': hp[ng[e[6]['member']]].append((e[0], e[6]['now_pct']))
    c = [(e[0], ng.get(e[6]['target'])) for e in p['ev'] if e[1] == heal and e[2] == 'heal' and e[3] == 'cast']
    X += rows(c, hp, tank, heal, p['mem'])
report('ours', X)
