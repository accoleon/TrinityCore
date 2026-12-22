"""release.py PULLS.pkl WORKDIR: every moment a member other than the tank first falls to 25 percent health or less between two bellows, what the recorded projections said of it
(the deadly timeline's lowest percent; the heal projection) in the 0.6 s around it, whether a raid cooldown went out within 1.5 s, and whether it died within 5 s."""
import sys, sqlite3, json; from common import *
W = sys.argv[2]; T = C.defaultdict(lambda: [0, 0]); rows = []; NAMES = {'Viad': 'Brew', 'Kuko': 'Resto', 'Tufl': 'Feral', 'Tret': 'Arms', 'Saed': 'Outlaw'}
for P in load(sys.argv[1]):
    if P['tag'] not in ('hv', 'hp', 'hy'): continue
    c = sqlite3.connect(f"file:{W}/{P['tag']}.sqlite?mode=ro", uri=True); o, z = c.execute("select opened_ms,ended_ms from encounter where id=?", (P['enc'],)).fetchone()
    q = ','.join(map(str, P['M'])); pr = C.defaultdict(list)
    for t, f, y, p in c.execute(f"select t,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and ((feature='timeline' and type='deadly') or (feature='heal' and type='projection'))", (P['run'], o, z)):
        d = json.loads(p); pr[NAMES.get(d['member'][:4])].append(((t - o) / 1000, 'deadly' if f == 'timeline' else 'heal', d['lowest_pct'] if f == 'timeline' else d['projected_pct']))
    B = bellows(P); raid = dedupe(P['raid'])
    for s in ('Resto', 'Arms', 'Outlaw', 'Feral'):
        last = -99
        for e in P['taken']:
            if e[1] != s or e[7] / e[8] > .25 or e[0] - last < 8 or e[0] < 0: continue
            last = e[0]; x = e[0]; n = [m for m in pr[s] if x - .6 <= m[0] <= x + .3]
            dl = min([v for _, k, v in n if k == 'deadly'], default=None); hl = min([v for _, k, v in n if k == 'heal'], default=None)
            cd = [r[2] for r in raid if x - 6 < r[0] < x + 1.5]; died = any(z == s and x - .1 <= y <= x + 5 for y, z, _ in P['died'])
            b = max([b['n'] for b in B if b['t'] <= x + .1], default=0); a = round(x - max([b['t'] for b in B if b['t'] <= x + .1], default=0), 1)
            rows.append((P['party'], round(x), s, round(e[7] / e[8] * 100), f'b{b}+{a}', dl and round(dl), hl and round(hl), cd, 'DIED' if died else ''))
            if e[7] <= 0: continue
            T['deadly timeline: ' + ('no row' if dl is None else 'at or under 0' if dl <= 0 else 'above 0'), 'raid cooldown near' if cd else 'none near'][0] += 1
            T['deadly timeline: ' + ('no row' if dl is None else 'at or under 0' if dl <= 0 else 'above 0'), 'raid cooldown near' if cd else 'none near'][1] += died
for k, v in sorted(T.items()): print(*k, '| moments', v[0], 'died', v[1])
for r in rows: print(*r)
