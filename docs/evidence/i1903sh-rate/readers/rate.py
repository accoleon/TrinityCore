"""Per route and specialization: damage a second at the same number of creatures struck, log and ours, nobody dead; `rate.py DB [SEC]`."""
from sh import *
def table(db, W_=W, routes=ROUTES, show=True, keys=None):
    out = {}
    for route in routes:
        L = load_ref(route); N = struck(L, 0, W_); O = [s for s in load_ours(db, route) if not keys or s.name in keys]
        ls = C.Counter(N.values()); ld = C.defaultdict(C.Counter)
        for d in L.dmg:
            k = N.get(int(d[0])) if d[0] >= 0 else None
            if k is not None: ld[d[1]][k] += d[3]
        os_ = C.Counter(); od = C.defaultdict(C.Counter); per = []
        for s in O:
            M = struck(s, 0, W_); os_.update(M.values()); q = C.defaultdict(C.Counter)
            for d in s.dmg:
                k = M.get(int(d[0])) if d[0] >= 0 else None
                if k is not None: od[d[1]][k] += d[3]
            per.append((s.name, len(M)))
        if show: print(f'\n## {route}: seconds with a blow and nobody dead: log {sum(ls.values())}, ours', per)
        if show: print('  seconds a key by creatures struck', ' '.join(f'{BINS[k][0]}-{BINS[k][1]}: {ls[k]}/{os_[k]/max(len(O),1):.0f}' for k in range(5)))
        for q in sorted(ld, key=lambda q: -sum(ld[q].values())):
            # both rates weighted with the log's seconds
            ks = [k for k in range(5) if ls[k] and os_[k] > 3]
            l = sum(ld[q][k] for k in ks); o = sum(od[q][k] / os_[k] * ls[k] for k in ks)
            out[route, q] = (o / l if l else 0, l / 1e6, o / 1e6)
            if show: print(f'  {q:20} log {l/1e6:5.0f} M ours {o/1e6:5.0f} M  ratio {o/max(l,1):.2f} |', ' '.join(f'{ld[q][k]/ls[k]/1e3:5.0f}/{od[q][k]/os_[k]/1e3:<5.0f}' for k in ks))
    return out
if __name__ == '__main__': table(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else W, keys=sys.argv[3].split(',') if len(sys.argv) > 3 else None)
