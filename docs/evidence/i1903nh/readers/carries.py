"""carries.py RAW BASE_HEADER WORK PK: with every recorded party's model at each boss, what the projection says of the boss alone, of the pack its route carries into it, and at Sentinel of
Winter of a Terra Rumbler left at some part of its health with and without that pack; by the base's header and by the tree's. PK: the pickles of ../../i1903mj/readers/mj.py (a creature's health)."""
import collections as C, pickle, statistics as st, sys
from pathlib import Path
import bosses as B
PK = Path(sys.argv[4])
ROWS = {241808: (122700, 0, 0), 241809: (37504, 0, 0), 241813: (87965, 17949, 418000), 241814: (49563, 0, 313000), 241872: (95172, 0, 0), 241874: (72013, 1395, 96000), 241911: (100943, 154286, 530000),
        245139: (28319, 0, 242000), 245145: (117140, 0, 0), 245190: (92960, 0, 0)}
PACK = {'The Hoardmonger': {241808: 2, 241809: 4, 241813: 1, 241814: 1}, 'Sentinel of Winter': {241874: 3, 241872: 2}, 'Nalorakk': {245139: 1, 245145: 2, 245190: 2}}
def health():
    out = C.defaultdict(list)
    for f in PK.glob('*.pkl'):
        P = pickle.load(open(f, 'rb')); dam = C.Counter(); ent = {}; dead = set()
        for e in P['ev']:
            if (e[2], e[3]) == ('damage', 'done'):
                g = e[4]['target_guid']; dam[g] += e[4]['amount']; ent[g] = e[4]['target_entry']
                if e[4].get('killed'): dead.add(g)
        for g in dead:
            if ent[g] in ROWS: out[ent[g]].append(dam[g] / 1.1 ** (P['lv'] - 24))
    return {e: st.median(v) for e, v in out.items()}
def main():
    base, tree, _ = B.libs(); H = health(); print('health at +24, median of the killed:', {e: f'{h/1e6:.1f}M' for e, h in sorted(H.items())})
    P = list(B.pulls()); lines = []; meta = {}
    def ask(p, name, pack, stays):
        k = 1.1 ** (p['lv'] - 24); e, t, o = B.ROW[p['boss']]
        T = [(H[x] * share * k, x, ROWS[x][0] * k, ROWS[x][1] * k, ROWS[x][2] * k, 0, 0, 0) for x, n, share in pack for _ in range(n)]
        w = B.line(p, 0, ()).split(); head = w[:20]; own = w[21:29]
        own[5], own[7] = '6.4' if pack else '0', '1' if stays else '0'; label = f"{p['id']}/{name}".replace(' ', '_'); head[0] = label; head[19] = '0'
        lines.append(' '.join(head + [str(len(T) + 1)] + [str(x) for y in T for x in y] + own)); meta[label] = (p, own); return label
    cases = []
    for p in P:
        full = [(e, n, 1.0) for e, n in PACK[p['boss']].items()]; sets = {'the carried pack': full}
        if p['boss'] == 'Sentinel of Winter':
            for h in (.17, .45, .61, 1.0): sets[f'Terra Rumbler {100*h:.0f} %'] = [(241911, 1, h)]
            for h in (.17, .45, .61, 1.0): sets[f'the pack and Terra Rumbler {100*h:.0f} %'] = [(241911, 1, h), *full]
        cases += [(p, n, ask(p, n, s, True)) for n, s in sets.items()]
    res = {}
    for name, prog in (('base', base), ('tree', tree)):
        w = B.run(prog, lines); alone = []
        for l in lines:   # the boss alone over the seconds the pack lives
            x = l.split(); y = x[:20]; y[18] = str(w[x[0]][0]); own = x[-8:]; own[7] = '0'; alone.append(' '.join(y + ['1'] + own))
        res[name] = (w, B.run(prog, alone))
    G = C.defaultdict(list)
    for p, n, l in cases: G[p['boss'], n, p['lv'], p['key']].append(l)
    lim = .32; ch = lambda d: B.ch(d) / 100
    print('boss, beside it, key, archive | parties | pack dead after s | whole chance base, tree | added base, tree | the tank\'s tree | taken base, tree')
    for (b, n, lv, key), v in G.items():
        r = {}
        for name in ('base', 'tree'):
            w, a = res[name]; add = [max(0, ch(w[l][1] - a[l][1])) for l in v]; r[name] = (st.median(ch(w[l][1]) for l in v), st.median(add), st.median(ch(w[l][2]) for l in v), sum(x <= lim and ch(w[l][2]) <= lim for x, l in zip(add, v)))
        print(f"{b:18s} {n:34s} +{lv} {key} | {len(v)} | {st.median(res['tree'][0][l][0] for l in v):.0f} | {100*r['base'][0]:.0f} % {100*r['tree'][0]:.0f} % | {100*r['base'][1]:.0f} % {100*r['tree'][1]:.0f} % | {100*r['tree'][2]:.0f} % | {r['base'][3]} {r['tree'][3]}")
if __name__ == '__main__': main()
