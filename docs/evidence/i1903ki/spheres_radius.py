"""From how near a lying Healing Sphere is taken: for every logged position of the monk, the distance to each lying sphere and whether a sphere is taken within 0.3 s."""
import json, math, bisect, collections as C, sys
o = json.load(open(sys.argv[1])); H = C.defaultdict(lambda: [0, 0]); S = C.defaultdict(lambda: [0, 0])
for r in o:
    e = r['ev']
    pos = sorted({(x['timestamp'], x['x'] / 100, x['y'] / 100, x.get('facing', 0) / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1})
    pt = [p[0] for p in pos]
    def at(t):
        i = bisect.bisect_left(pt, t); c = [pos[j] for j in (i - 1, i) if 0 <= j < len(pos)]
        p = min(c, key=lambda p: abs(p[0] - t)); return p if abs(p[0] - t) < 60 else None
    sp = sorted((x['timestamp'], x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506))
    he = sorted(x['timestamp'] for x in e['heal'] if x['abilityGameID'] in (124507, 178173))
    ex = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] in (322101, 322729)]
    # only spheres that spawned with none lying: their heal is the next one, so the pairing is exact
    lying = 0; ev = sorted([(t, 0, a) for t, a in sp] + [(t, 1, 0) for t in he])
    for i, (t, k, a) in enumerate(ev):
        if k == 0 and lying == 0:
            nx = ev[i + 1] if i + 1 < len(ev) else None; p = at(t)
            if nx and p:
                f = p[3] + (-math.pi / 2 if a == 124503 else math.pi / 4); q = (p[1] + 1.5 * math.cos(f), p[2] + 1.5 * math.sin(f))
                end = nx[0]; took = nx[1] == 1 and not any(-1800 <= x - nx[0] <= 400 for x in ex)
                for j in range(bisect.bisect_left(pt, t + 1), len(pos)):
                    if pt[j] > end: break
                    d = math.dist(q, pos[j][1:3]); b = min(10, int(d * 4) / 4); S[b][0] += 1; S[b][1] += took and end - pt[j] <= 100
        lying += 1 if k == 0 else -1
print('distance yd: positions, share followed within 0.1 s by the heal'); 
for b in sorted(S): print(b, S[b][0], round(S[b][1] / S[b][0], 2))
