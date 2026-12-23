"""tank_stats.py: per tank specialization, source and key: what of the raw damage on the tank its own absorbs and others' took, what reached its health, its own healing and others' against that."""
import pickle, statistics as st, collections as C
from fights import W
F = [f for s in 'ks kt ky3 ky5 jx mj ref'.split() for f in pickle.load(open(f'{W}/f_{s}.pkl', 'rb'))]
if __name__ == '__main__':
    G = C.defaultdict(list)
    for f in F:
        if f['boss'] or sum(f['t_raw']) <= 0 or len(f['life']) < 4: continue
        G[f['spec'], 'log' if f['src'] == 'ref' else 'ours', f['level']].append(f)
    print('spec side key | fights | raw k/s | reach (lost/raw) | own absorbs/raw | others absorbs/raw | own heal/lost all, effective | others heal/lost | own heal all per second of max health | party M/s | tank died | any died')
    for k, v in sorted(G.items()):
        S = lambda x: sum(sum(f[x]) for f in v); n = sum(len(f['t_raw']) for f in v); raw = S('t_raw'); lost = S('t_lost'); mx = st.median(f['maxhp'].get('t', 0) or max(f['maxhp'].values()) for f in v)
        td = sum(any(d[1] == 't' for d in f['deaths']) for f in v)
        print(*k, '|', len(v), '|', round(raw / n / 1e3), '|', *(f'{x:.2f} |' for x in (lost / raw, S('t_own_abs') / raw, S('t_ext_abs') / raw)), f"{S('t_own_heal') / lost:.2f} {S('t_own_eff') / lost:.2f} | {S('t_ext_heal') / lost:.2f} | {S('t_own_heal') / n / mx:.3f} | {S('dmg') / n / 1e6:.2f} | {td} | {sum(bool(f['deaths']) for f in v)}")
