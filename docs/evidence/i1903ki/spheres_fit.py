"""Replay the ranked runs' spheres on the monk's own track for several pick-up distances: which one gives the logged heals? And what a Spinning Crane Kick does to the spheres."""
import json, math, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1]))
def run(R, arm=0, pull=True, off=1.5):
    foot = over = out = eh = 0; ages = []
    for r in o:
        e = r['ev']
        pos = sorted({(x['timestamp'], x['x'] / 100, x['y'] / 100, x.get('facing', 0) / 100) for k in ('heal', 'casts') for x in e[k] if 'x' in x and x.get('resourceActor') == 1})
        sp = sorted((x['timestamp'], 1, x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506))
        ex = [(x['timestamp'], 2, 0) for x in e['casts'] if x['abilityGameID'] == 322101]; sck = [(x['timestamp'], 3, 0) for x in e['casts'] if x['abilityGameID'] == 322729 and pull]
        live = []; prev = None
        for v in sorted([(p[0], 0, p) for p in pos] + sp + ex + sck, key=lambda v: v[:2]):
            t = v[0]
            while live and t - live[0][0] >= 30000: live.pop(0); out += 1
            if v[1] == 0:
                p = v[2]
                if prev:
                    ax, ay, bx, by = prev[1], prev[2], p[1], p[2]; L = (bx - ax) ** 2 + (by - ay) ** 2
                    for s in list(live):
                        if t - s[0] < arm: continue
                        u = 0 if L == 0 else max(0, min(1, ((s[1] - ax) * (bx - ax) + (s[2] - ay) * (by - ay)) / L))
                        if s[0] > prev[0] : u = max(u, (s[0] - prev[0]) / max(1, p[0] - prev[0]))
                        if math.hypot(s[1] - ax - u * (bx - ax), s[2] - ay - u * (by - ay)) <= R: live.remove(s); foot += 1; ages.append((t - s[0]) / 1000)
                prev = p
            elif v[1] == 1:
                if len(live) >= 5: live.pop(0); over += 1
                if prev: f = prev[3] + (-math.pi / 2 if v[2] == 124503 else math.pi / 4); live.append((t, prev[1] + off * math.cos(f), prev[2] + off * math.sin(f)))
            else: (eh := eh + len(live)); live.clear()
    return foot, over, out, eh, round(st.median(ages), 1) if ages else 0
print('distance: on foot, by a sixth sphere, ran out, Expel Harm or Spinning Crane Kick, median age on foot')
for R in (0.25, 0.5, 0.75, 1.0, 1.25, 1.4): print(R, run(R))
print('logged: sixth 5373, ran out', sum(1 for r in o for x in r['ev']['heal'] if x['abilityGameID'] == 178173), 'all 124507', sum(1 for r in o for x in r['ev']['heal'] if x['abilityGameID'] == 124507))
A = C.Counter(); D = []; Z = C.defaultdict(list)
for r in o:
    e = r['ev']; ev = sorted([(x['timestamp'], 1) for x in e['casts'] if x['abilityGameID'] in (124503, 124506)] + [(x['timestamp'], -1) for x in e['heal'] if x['abilityGameID'] in (124507, 178173)])
    T = [x[0] for x in ev]; cum = [0]
    for _, d in ev: cum.append(cum[-1] + d)
    for name, sid, win in (('Spinning Crane Kick', 322729, 2500), ('Expel Harm', 322101, 400), ('Blackout Kick, for comparison', 205523, 2500)):
        for x in e['casts']:
            if x['abilityGameID'] != sid: continue
            i, j = bisect.bisect_left(T, x['timestamp'] - 5), bisect.bisect_right(T, x['timestamp'] + win)
            Z[name].append((cum[i], -sum(d for _, d in ev[i:j] if d < 0)))
            if sid == 322729: D += [t - x['timestamp'] for t, d in ev[i:j] if d < 0]
for k, v in Z.items():
    print(k, 'casts', len(v), {n: (sum(1 for a in v if a[0] == n), round(st.mean([a[1] for a in v if a[0] == n]), 2)) for n in sorted({a[0] for a in v})}, '(lying: casts, heals in the window)')
print('ms after Spinning Crane Kick', [round(z) for z in st.quantiles(D, n=10)])
