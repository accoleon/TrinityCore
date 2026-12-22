"""dev.py: a set of rotation files on recorded fights: healing side (deaths, effective healing) and damage side.
table(files, kinds, seeds): kinds 'trash200','trash300','trash400' (i1903fs's thinned or filled gathers of 7 and more), 'trash' (every gather as recorded, to its first death), 'boss' (The Hoardmonger as recorded), 'boss115' (losses x 1.15)
A fight stands for one of its two halves by its party: half 0 to choose, half 1 held out."""
import sys, os, pickle, collections, random, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dsim, sim
from concurrent.futures import ProcessPoolExecutor
TMP = os.environ.get('GD_TMP', '/tmp/gd')
G = pickle.load(open(TMP + '/G.pkl', 'rb')); B = pickle.load(open(TMP + '/B.pkl', 'rb')); ROWS = {}
import ev  # i1903fs: thins or fills the gathers of 7 and more
ev.G = [g for g in G if g['mx'] >= 7]; ev.W = ev.wins()
half = lambda key: zlib.crc32(str(key).encode()) % 2
def cases(kind):
    if kind.startswith('trash') and len(kind) > 5:
        l = int(kind[5:]); return [(i, end, L, l) for i, end, L, b in ev.W if .33 <= l * 1e3 / L <= 3]
    if kind == 'trash': return [(i, min(g['first'] or g['n'], g['n'], 90), None, None) for i, g in enumerate(G) if min(g['first'] or g['n'], g['n']) >= 15 and g['mx'] >= 2]
    return [(i, min((g['first'] or 1e9) + 1, g['n'], 120), None, float(kind[4:] or 100) / 100) for i, g in enumerate(B) if min(g['first'] or 1e9, g['n']) >= 25]
def one(a):
    f, kind, seed, opt = a; R = ROWS.get(f) or ROWS.setdefault(f, dsim.Rows(f)); out = []
    for i, end, L, x in cases(kind):
        if kind.startswith('trash') and L: g = ev.dense(i, end, L, x, seed * 1000 + i); fac = 1.; hk = ('t', g['set'], ev.G[i]['i'])
        elif kind == 'trash': g = G[i]; fac = 1.; hk = ('t', g['set'], g['i'])
        else: g = B[i]; fac = x; hk = ('b', g['set'], g['party'], i)
        s = dsim.play(g, R, end, factor=fac, seed=seed * 1000 + i, opt=opt); t = min(end, s.dead.get(s.h, 1e9))
        fd = min(s.dead.items(), key=lambda q: q[1]) if s.dead else None
        out.append(dict(h=half(hk), id=hk, t=t, end=end, eff=s.eff, raw=s.raw, died=bool(s.dead), who=fd and g['role'][fd[0]], dt=fd[1] if fd else None, dmg=sum(s.dmg.values()), by=dict(s.dmg), dc=dict(s.dcast), cnt=dict(s.cnt), low=s.low[2] + s.low[3], fs=s.fsup, mx=g['mx']))
    return a[:3] + (str(opt or ''),), out
def table(files, kinds, seeds=8, opts=({},), show=True):
    J = [(f, k, s, o) for f in files for k in kinds for s in range(seeds) for o in opts]; D = collections.defaultdict(list)
    with ProcessPoolExecutor(24) as ex:
        for (f, k, s, o), out in ex.map(one, J, chunksize=2): D[f, k, o] += [dict(x, seed=s) for x in out]
    if show:
        for k in kinds:
            print(f'## {k}: fights, member dies % (tank/healer/dealer), effective healing k/s, time with a member under 60%, damage k/s without Acid Rain, casts a minute Flame Shock / Lava Burst (instant) / Chain Lightning / Lightning Bolt; half 0 | half 1')
            for f in files:
                for o in opts: print(f'{os.path.basename(f)[4:-4]:>16s} {str(o or ""):s}' + ' | '.join(line([x for x in D[f, k, str(o or "")] if x['h'] == h], seeds) for h in (0, 1)), flush=True)
    return D
def line(v, seeds):
    n = len(v); T = sum(x['t'] for x in v); w = collections.Counter(x['who'] for x in v); c = collections.Counter(); 
    for x in v: c.update(x['dc'])
    return f"{n // seeds:4d} {100 * sum(x['died'] for x in v) / n:5.1f} ({100 * w['t'] / n:.0f}/{100 * w['h'] / n:.0f}/{100 * w['d'] / n:.0f}) {sum(x['eff'] for x in v) / T / 1e3:5.0f} {100 * sum(x['low'] for x in v) / T:4.1f}% dmg {sum(x['dmg'] for x in v) / T / 1e3:5.1f} " + '/'.join(f'{60 * c[s] / T:.1f}' for s in (470411, 51505, 'surge', 188443, 188196)) + ' tot ' + '/'.join(f"{60 * sum(x['cnt'].get(s, 0) for x in v) / T:.1f}" for s in (444995, 5394, 61295, 1064, 8004))
