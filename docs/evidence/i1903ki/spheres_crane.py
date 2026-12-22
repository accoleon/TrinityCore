"""Does Spinning Crane Kick bring the lying spheres? Heals that no sixth sphere caused, after a Spinning Crane Kick and after a Blackout Kick, by the spheres lying, and how far the monk moved."""
import json, math, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); Z = C.defaultdict(list)
for r in o:
    e = r['ev']; sp = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] in (124503, 124506)]; sps = set(sp) | {t + 1 for t in sp}
    he = [x['timestamp'] for x in e['heal'] if x['abilityGameID'] in (124507, 178173)]
    ev = sorted([(t, 1) for t in sp] + [(t, -1) for t in he]); T = [x[0] for x in ev]; cum = [0]
    for _, d in ev: cum.append(cum[-1] + d)
    eh = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322101]
    pos = sorted({(x['timestamp'], x['x'] / 100, x['y'] / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1}); pt = [p[0] for p in pos]
    near = lambda t: pos[min(len(pos) - 1, bisect.bisect_left(pt, t))]
    for name, sid in (('Spinning Crane Kick', 322729), ('Blackout Kick', 205523)):
        for x in e['casts']:
            t = x['timestamp']
            if x['abilityGameID'] != sid or any(-500 <= y - t <= 4000 for y in eh): continue
            n = cum[bisect.bisect_left(T, t - 5)]
            if not 1 <= n <= 5: continue
            i, j = bisect.bisect_left(T, t), bisect.bisect_right(T, t + 3000)
            own = sum(1 for u, d in ev[i:j] if d < 0 and u not in sps); new = sum(1 for u, d in ev[i:j] if d > 0)
            mv = math.dist(near(t)[1:], near(t + 3000)[1:]); Z[name, 'moved under 3 yd' if mv < 3 else 'moved farther'].append((n, own, new))
for k, v in sorted(Z.items()): print(k, 'casts', len(v), 'spheres lying', round(st.mean(a[0] for a in v), 2), 'taken within 3 s without a sixth', round(st.mean(a[1] for a in v), 2), 'new', round(st.mean(a[2] for a in v), 2), 'share of (lying + new)', round(sum(a[1] for a in v) / sum(a[0] + a[2] for a in v), 2))
