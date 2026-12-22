"""hazard.py: over the recorded seconds, the tank deaths per unit of a loss measure: does one constant hold for every specialization? Seconds up to the first death of the tank; health and healing as measured."""
import collections as C
from tank_stats import F
def sm(v, w=5): return [sum(v[max(0, i - w + 1):i + 1]) / min(w, i + 1) for i in range(len(v))]
def measures(f):
    m = f['maxhp'].get('t') or max(f['maxhp'].values()); 
    if f['src'] == 'ref': m = 1.75e6 if f['spec'] == 'Blood' else 1.6e6
    td = next((s for s, r, *_ in f['deaths'] if r == 't'), None); n = len(f['t_raw']) if td is None else min(len(f['t_raw']), int(td) + 1)
    L, O, A, X, R = (sm(f[k][:n]) for k in ('t_lost', 't_own_heal', 't_own_abs', 't_ext_heal', 't_raw'))
    return td is not None, dict(raw2=sum((r / m) ** 2 for r in R), loss2=sum((l / m) ** 2 for l in L), net2=sum((max(0, l - o) / m) ** 2 for l, o in zip(L, O)), netall2=sum((max(0, l - o - x) / m) ** 2 for l, o, x in zip(L, O, X)), loss1=sum(L) / m, net1=sum(max(0, l - o) for l, o in zip(L, O)) / m, sec=n)
if __name__ == '__main__':
    G = C.defaultdict(lambda: [0, 0, C.Counter()])
    for f in F:
        if f['boss'] or len(f['life']) < 4 or sum(f['t_raw']) <= 0: continue
        d, x = measures(f); g = G[f['spec'], 'log' if f['src'] == 'ref' else 'ours', f['level']]; g[0] += 1; g[1] += d; g[2].update(x)
    ks = 'raw2 loss2 net2 netall2 loss1 net1 sec'.split(); print('spec side key fights deaths |', *(f'{k} sum (deaths per unit) |' for k in ks))
    for k, (n, d, x) in sorted(G.items()): print(*k, n, d, '|', *(f'{x[q]:.1f} ({d / x[q]:.3f}) |' for q in ks))
