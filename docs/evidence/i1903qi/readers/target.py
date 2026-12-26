#!/usr/bin/env python3
"""target.py LOGS.json DB:RUN ... - whom the caster picks: role, two auras on one member at once, a second cast while another's aura stands;
auras that stand 3 s or longer: hits on the bearer and on neighbours by age, the bearer's lowest health."""
import sys, json, sqlite3, collections, statistics as st
from surge import logs, ours, AURA, HIT, D
def report(name, keys, role):
    C = collections.Counter(); R = collections.Counter(); own = D(int); nb = D(int); n = len(keys); act = D(int)
    for k in keys:
        A = sorted(k['auras'])
        for a in A:
            R[role(k, a[2])] += 1
        for x in range(len(A)):
            others = [b for b in A[:x] if b[1] > A[x][0]+.05]
            if others:
                C['cast while another stands'] += 1; C['on the same member'] += any(b[2] == A[x][2] for b in others)
            near = [b for b in A[:x] if A[x][0]-b[0] < 1.5 and b[3] != A[x][3]]
            if near: C['cast within 1.5 s of another caster'] += 1; C['within 1.5 s, same member'] += any(b[2] == A[x][2] for b in near)
        for a in A:
            C['auras'] += 1; C['stand >=3 s'] += a[1]-a[0] >= 3; C['stand >=5 s'] += a[1]-a[0] >= 5
            for s in range(10):
                if a[1]-a[0] >= s-.1: act[s] += 1
        for h in k['hits']:
            c = [a for a in A if a[0]-.2 <= h[0] <= a[1]+.3 and a[3] == h[2]]
            mine = [a for a in c if a[2] == h[1] and abs((h[0]-a[0]) - round(h[0]-a[0])) < .25]
            c2 = mine or [a for a in c if abs((h[0]-a[0]) - round(h[0]-a[0])) < .25]
            if not c2: C['unmatched'] += 1; continue
            a = c2[0]; (own if mine else nb)[round(h[0]-a[0])] += 1
    print(f'{name}: keys {n}', dict(C)); print('   roles', {r: f'{100*v/sum(R.values()):.0f}%' for r, v in R.items()})
    print('   ticks per standing aura by second: bearer', [f'{own[s]/max(1, act[s]):.2f}' for s in range(10)], 'neighbours', [f'{nb[s]/max(1, act[s]):.2f}' for s in range(10)])
if __name__ == '__main__':
    raw = {('log-'+k): v for k, v in json.load(open(sys.argv[1])).items()}
    T = D(dict)
    for k, r in raw.items():
        pd = r['meta']['playerDetails']; pd = pd.get('data', pd); pd = pd.get('playerDetails', pd)
        for ro, L in pd.items():
            for p in L: T[k][p['id']] = {'tanks': 'tank', 'healers': 'healer'}.get(ro, 'dps')
    report('logs', list(logs(sys.argv[1])), lambda k, g: T[k['name']].get(g, '?'))
    allk = []; U = {}
    for a in sys.argv[2:]:
        p, run = a.split(':')[:2]; c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
        for i, g, ro in c.execute('select instance_id,guid,role from keystone_member m join keystone_run k on k.id=m.keystone_run where run_id=?', (run,)): U[p.split('/')[-1][:2], i, g] = ro
        ks = list(ours(a)); allk += ks
        if '-v' in sys.argv: report('ours '+a, ks, lambda k, g: '')
    report('ours', allk, lambda k, g: U.get((k['name'][:2], int(k['name'].split(' i')[-1]), g)))
