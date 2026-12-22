"""Where a Healing Sphere lands and from how near it is taken, from the monk's own positions in the ranked runs' events."""
import json, math, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1]))
D49, D81 = [], []; res = C.defaultdict(list); alt = C.Counter(); over = []; quick = C.Counter(); missed = []; miss_t = C.Counter()
for r in o:
    e = r['ev']
    pos = sorted((x['timestamp'], x['x'] / 100, x['y'] / 100, x.get('facing', 0) / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1)
    pt = [p[0] for p in pos]
    def at(t):
        i = bisect.bisect_left(pt, t); c = [pos[j] for j in (i - 1, i) if 0 <= j < len(pos)]
        p = min(c, key=lambda p: abs(p[0] - t)); return p if abs(p[0] - t) < 250 else None
    sp = sorted((x['timestamp'], 0, x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506))
    for a, b in zip(sp, sp[1:]): alt[a[2] != b[2]] += 1
    he = sorted((x['timestamp'], 1, x['abilityGameID']) for x in e['heal'] if x['abilityGameID'] in (124507, 178173))
    ex = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322101]; sck = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322729]
    live = []
    for t, k, a in sorted(sp + he):
        p = at(t)
        if k == 0:
            q = None
            if p:
                f = p[3] + (-math.pi / 2 if a == 124503 else math.pi / 4); q = (p[1] + 1.5 * math.cos(f), p[2] + 1.5 * math.sin(f))
            live.append((t, q, a)); continue
        if not live: continue
        if a == 178173: live.pop(0); continue
        if any(0 <= t - x <= 400 for x in ex) or any(-100 <= t - x <= 1800 for x in sck): live.pop(0); continue
        full = len(live) >= 6 or (len(live) == 5 and False)
        if full: over.append(t - live[-1][0]); live.pop(0); continue
        c = [(math.dist(q, p[1:3]), i) for i, (s, q, _) in enumerate(live) if q and p]
        if not c: live.pop(0); continue
        d, i = min(c); res['dist'].append(d); res['age'].append(t - live[i][0]); live.pop(i)
q = lambda v: [round(x, 2) for x in st.quantiles(v, n=10)]
print('124503 and 124506 alternate', alt)
print('sixth sphere: ms from its spawn to the heal', q(over), len(over))
print('taken on foot', len(res['dist']), 'yards from the monk to the nearest lying sphere at the heal', q(res['dist'])); print('its age ms', q(res['age']))
