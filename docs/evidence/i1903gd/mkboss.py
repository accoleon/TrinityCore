"""mkboss.py: our pulls of The Hoardmonger as fights the replay reads (the shape of i1903fs/mk.py), and the healer's walks of the trash gathers -> /tmp/gd/B.pkl, /tmp/gd/G.pkl
moving: [(from, to)] seconds in which the healer walks faster than 2 yd/s"""
import os, sys, pickle, collections, math, bisect, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import load
from concurrent.futures import ProcessPoolExecutor
L, mpc = load.L, load.mpc
ARCH = dict(load.ARCH, dh='i1903dh/bots-events-final.sqlite.zst:3,5,6')
def walks(pos, n):
    ts = [p[0] for p in pos]; mv = []
    for s in range(int(n * 2)):
        t = s / 2 + .25; i = bisect.bisect_right(ts, t - .5) - 1; j = bisect.bisect_left(ts, t + .5)
        if i >= 0 and j < len(pos) and pos[j][0] - pos[i][0] <= 3 and math.hypot(pos[j][1] - pos[i][1], pos[j][2] - pos[i][2]) / (pos[j][0] - pos[i][0]) > 2: mv.append(s)
    return mv
def pulls(k):
    o = mpc.Ours(str(L.RT / 'evidence' / ARCH[k])); out = []
    for P in o.parties(24, None):
        role = {m['name']: m['role'][0] for m in P.members.values()}
        if sorted(role.values()) != ['d', 'd', 'd', 'h', 't']: continue
        hits = []
        for g, m in P.members.items():
            hits += [(t, d['amount'] or 0, d.get('target_guid'), d['target_entry']) for t, _, d in o.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and d.get('amount')]
        hits.sort(); bt = [t for t, a, g, e in hits if e == 241812]; seg = []
        for t in bt:
            if not seg or t - seg[-1][1] > 15000 or any(seg[-1][1] < w < t for w in P.wipes): seg.append([t, t])
            seg[-1][1] = t
        for a, b in seg:
            n = (b - a) / 1000
            if n < 25: continue
            S = lambda t: (t - a) / 1000; life = {}
            for t, x, g, e in hits:
                if a <= t <= b: v = life.get(g); life[g] = (min(v[0], S(t)), max(v[1], S(t))) if v else (S(t), S(t))
            alive = [sum(x <= s + 1 and y >= s for x, y in life.values()) for s in range(int(n) + 2)]
            mx, loss, oth, dead = {}, {m: [] for m in role}, {m: [] for m in role}, []
            for g, m in P.members.items():
                for t, _, d in o.rows([g], 'damage', 'taken', a, b + 1500, P.run):
                    mx[m['name']] = max(mx.get(m['name'], 0), d.get('max_hp') or 0)
                    if d.get('health_removed'): loss[m['name']].append((S(t), d['health_removed']))
                    if d.get('killed'): dead.append((S(t), m['name']))
                if role[m['name']] != 'h':
                    for t, _, d in o.rows([g], 'heal', 'done', a, b, P.run):
                        if d.get('target') in role: oth[d['target']].append((S(t), d['effective'] + .25 * (d.get('overheal') or 0), m['name'] != d['target']))
            h = next(m for m in role if role[m] == 'h'); hg = next(g for g, m in P.members.items() if m['name'] == h)
            dis = [S(t) for t, _, d in o.rows([hg], 'rotation', ('dispel_cast',), a, b, P.run)]
            pos = [(S(t), x, y) for t, x, y in o.con.execute('select t,x,y from event where guid=? and run_id=? and t between ? and ? and x is not null order by t', (hg, P.run, a, b))]
            A = sorted((t, m, x / mx[m] * 100) for m in loss for t, x in loss[m] if mx.get(m)); ph = []; j = 0
            while j < len(A):
                e = j
                while e < len(A) and A[e][0] - A[j][0] < .6: e += 1
                q = collections.Counter()
                for t, m, x in A[j:e]: q[m] += x
                v = sorted(q.values(), reverse=True)
                if len(v) >= 3 and v[2] >= 12: ph.append((A[j][0], v[2])); j = e
                else: j += 1
            dead.sort(); hd = min([t for t, m in dead if m == h] or [n])
            cs = collections.Counter(c[1] for c in mpc.dedupe_casts(mpc.our_casts(P, hg, a, a + int(min(n, hd) * 1000), mpc.ALL_SOURCES)))
            hdm = sum(d.get('amount') or 0 for t, _, d in o.rows([hg], 'damage', 'done', a, a + int(min(n, hd) * 1000), P.run) if d.get('target_entry'))
            out.append(dict(set=k, party=P.label.split()[-1], n=n, alive=alive, mx=max(alive), role=role, h=h, max={m: mx.get(m) or 1.1e6 for m in role}, loss=loss, other=oth, dispels=dis, phit=ph, draw=-1, walk=0, first=dead[0][0] if dead else None, dead=dead, moving=walks(pos, n), casts=cs, hend=min(n, hd), hdmg=hdm))
    return out
if __name__ == '__main__':
    with ProcessPoolExecutor(4) as ex: B = sum(ex.map(pulls, ARCH), [])
    for b in B: print(b['set'], b['party'], round(b['n']), 'first death', b['first'] and round(b['first']), 'loss k/s', round(sum(x for v in b['loss'].values() for t, x in v if t < (b['first'] or b['n'])) / (b['first'] or b['n']) / 1e3), 'creatures', b['mx'], 'moving', f"{len(b['moving']) / 2 / b['n']:.0%}")
    pickle.dump(B, open(os.environ.get('GD_TMP', '/tmp/gd') + '/B.pkl', 'wb'))
    G = pickle.load(open('/tmp/fs/G.pkl', 'rb')); H = {k: [h for h in pickle.load(open(f'/tmp/fs/h_{k}.pkl', 'rb')) if h] for k in ('dn', 'dj', 'df', 'dd', 'dg')}; ix = collections.Counter(); O = pickle.load(open('/tmp/fs/both.pkl', 'rb'))[3:]
    k = [i for i, o in enumerate(O) if sorted(o['role'].values()) == ['d', 'd', 'd', 'h', 't']]; assert len(k) == len(G)
    for g, i in zip(G, k):
        o = O[i]; assert o['h'] == g['h'] and o['n'] == g['n']; g['moving'] = walks([(p[0], p[1], p[2]) for p in o['pos']], g['n']); hd = min([t for t, m in g['dead'] if m == g['h']] or [g['n']]); g['hend'] = hd
        g['casts'] = collections.Counter(c[2] for c in o['casts'] if 0 <= c[0] < hd); g['i'] = i
    pickle.dump(G, open(os.environ.get('GD_TMP', '/tmp/gd') + '/G.pkl', 'wb')); print(len(B), len(G))
