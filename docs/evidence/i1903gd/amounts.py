"""amounts.py: damage a hit by spell: critical share, median normal and critical hit, Flame Shock on the target at the hit. Reads sides.pkl"""
import os, pickle, collections, statistics as st, bisect
R = pickle.load(open(os.environ.get('GD_TMP', '/tmp/gd') + '/sides.pkl', 'rb')); D = collections.defaultdict(list)
for r in R:
    fs = collections.defaultdict(list)
    for t, sp, a, g, e, p, c in r['dmg']:
        if sp in (188389, 470411): fs[g].append(t)
    for t, sp, a, g, e, p, c in r['dmg']:
        up = any(-3.5 < x - t < 3.5 for x in fs.get(g, ())); k = r['label'] if r['side'] == 'ref' else 'ours ' + r['label'][:2]
        D[sp, k].append((a, c, up))
for sp, n in ((285452, 'Lava Burst'), (188443, 'Chain Lightning'), (188196, 'Lightning Bolt'), (378597, 'Acid Rain'), (188389, 'Flame Shock')):
    print('##', n)
    for k in ('+24', '+25', '+25b', '+25c', '+22', '+19', '+18', '+17', 'ours dj', 'ours dn', 'ours dm', 'ours nw'):
        v = D[sp, k]
        if not v: continue
        for u in ((1, 0) if sp == 285452 else (None,)):
            w = [x for x in v if u is None or x[2] == u]
            if not w: continue
            m = lambda q: f'{st.median(q) / 1e3:.1f}k' if q else '-'
            print(f"{k:8s} {'' if u is None else 'Flame Shock on it' if u else 'no Flame Shock'} n={len(w)} critical {100 * sum(x[1] for x in w) / len(w):.0f}% normal {m([x[0] for x in w if not x[1]])} critical {m([x[0] for x in w if x[1]])} mean {sum(x[0] for x in w) / len(w) / 1e3:.1f}k")
