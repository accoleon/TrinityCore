"""How fast Spinning Crane Kick draws a lying sphere: a standing monk's first heal without a sixth sphere after the cast, by the distance of the nearest lying sphere.  usage: spheres_speed.py LOGS.json ..."""
import json, math, bisect, sys, statistics as st, collections as C
rows = []
for f in sys.argv[1:]:
    for r in json.load(open(f)):
        e = r['ev']
        pos = sorted({(x['timestamp'], x['x'] / 100, x['y'] / 100, x.get('facing', 0) / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1})
        if len(pos) < 10: continue
        pt = [p[0] for p in pos]; at = lambda t: pos[min(len(pos) - 1, bisect.bisect_left(pt, t))]
        sp = sorted((x['timestamp'], x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506)); he = sorted(x['timestamp'] for x in e['heal'] if x['abilityGameID'] in (124507, 178173)); eh = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322101]
        for x in e['casts']:
            t = x['timestamp']
            if x['abilityGameID'] != 322729 or any(-300 < y - t < 3000 for y in eh): continue
            n = sum(1 for s in sp if s[0] < t) - sum(1 for h in he if h < t)
            if not 1 <= n <= 5: continue
            seg = [p for p in pos if t - 300 <= p[0] <= t + 2500]; p = at(t)
            if any(math.dist(p[1:3], s[1:3]) > .6 for s in seg): continue
            d = []
            for s, a in [s for s in sp if s[0] < t][-n:]: c = at(s); fa = c[3] + (-math.pi / 2 if a == 124503 else math.pi / 4); d.append(math.dist((c[1] + 1.5 * math.cos(fa), c[2] + 1.5 * math.sin(fa)), p[1:3]))
            ns = {s[0] + k for s in sp for k in (-1, 0, 1)}; got = [h - t for h in he if 0 <= h - t <= 3500 and h not in ns]
            rows.append((sorted(round(a, 1) for a in d), got))
for a in sorted(rows): print(a)
