import pickle, sys, collections as C
for a in sys.argv[1:]:
    n, f = a.split('='); X = pickle.load(open(f, 'rb'))
    T = {}
    for s, v in X.items():
        for g in v['G']:
            p = g['pulls']; ps = p if isinstance(p, str) else ','.join(map(str, p))
            h = int(float(ps.split(',')[0])) if ps else None
            if h is not None and 16 <= h <= 21:
                k = (20 if s[0] == 'v' else 24, h); v_ = T.setdefault(k, [0, 0, 0, 0])
                v_[0] += 1; d = g['deaths']; d = d if isinstance(d, int) else len(d); v_[1] += d > 0; v_[2] += bool(g['wipes']); v_[3] += d
    for lv in (20, 24):
        K = [v for k, v in T.items() if k[0] == lv]; tot = [sum(x[i] for x in K) for i in range(4)]
        print(f"{n} +{lv}: pulls 16-21 gathers {tot[0]}, with a death {tot[1]}, wiped {tot[2]}, deaths {tot[3]}; by head pull " + ', '.join(f"{k[1]}: {v[1]}/{v[0]} ({v[2]}w)" for k, v in sorted(T.items()) if k[0] == lv))
