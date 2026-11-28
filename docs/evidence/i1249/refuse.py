import sqlite3, json, sys, collections
for path in sys.argv[1:]:
    db = sqlite3.connect(path)
    rows = db.execute("select t, payload from event where type='move_refused' order by t").fetchall()
    cls = collections.Counter(); names = collections.Counter(); rate = []
    perpull = collections.Counter(); prev = {}
    for t, p in rows:
        p = json.loads(p)
        if p.get('kind') != 'chase': continue
        n = p.get('refused', 0)
        if 'nearest_yd' in p:
            sm = p['nearest_yd'] - p['nearest_aggro_yd'] - 5 - p['extra_yd']
            c = 'roam' if abs(sm - p['margin_yd']) > 0.05 else 'static'
        else: c = 'none'
        cls[c] += n; names[(c, p.get('nearest_name'))] += n
        perpull[(p['group'][-2:], p['pull_n'])] += n
        g = p['group']
        if g in prev and 2900 <= t - prev[g] <= 3600: rate.append(n / ((t - prev[g]) / 1000))
        prev[g] = t
    print('==', path.split('/')[-1], dict(cls))
    print('  per s of continuous refusal (median):', sorted(rate)[len(rate)//2] if rate else None)
    print('  top nearest:', names.most_common(8))
    print('  top pulls:', perpull.most_common(10))
