"""The whole key by key level, +15 to +25: the median, the 10-90 percent and the share of draws in time with none to three deaths. The limit is 1921 s.

usage: python3 levels.py [--samples N] [--levels 15,16] [--walk YD_S] [--bosses] [--walks] [--overlap 2] [--model fl] [--deaths S]

One draw is one party: its learned values (i1903ex's deciles of the +24 parties), then every part of the key in order.
  route pulls 1-12       i1903ex's overlap_sim.py with the server's projection (BotGatherProjection.h of slice/i1903ea 52afad5978f, i1903fi's gather sizes), as i1903ea's gather_values.py
  to The Hoardmonger     i1903ff's 153-338 s, most likely 210; below +20 route pull 13 is not carried: i1903fk's 38 s at +24 more
  route pulls 16-27      i1903fl's second_sim.py with the same projection (--model fl: its own copy of the older rules)
  bosses                 i1903fl's ranges at +24 times (health factor)^p, p drawn 0.75-1 (the references' own slope is 0.69 and 0.77, with better players at each level)
Level: ChallengeModeRun::GetLevelMultiplier: 1.07 a level to +10, 1.10 a level above, health and damage alike; Tyrannical and Fortified both run from +12.
Bloodlust: 30% for 40 s at the first stand and at route pull 20 (the guide's `lust route` lines); Nalorakk's is in the references' time. Major cooldowns: all
ready at the first stand, 2 / 1.34 of the learned curve for 20 s, after that the curve holds their mean (BurstPlan).
A death costs --deaths seconds (35: 15 of Xal'atath's Guile, about 20 of one member's missing damage and the walk back). No wipe."""
import collections, ctypes, json, math, multiprocessing as mp, os, pathlib, pickle, random, sqlite3, statistics as st, subprocess, sys, types
HERE = pathlib.Path(__file__).resolve().parent; EV = HERE.parent; EA = '52afad5978f'; LIMIT = 1921
arg = lambda k, d: type(d)(sys.argv[sys.argv.index(k) + 1]) if k in sys.argv else d
F = lambda level: 1.10 ** (level - 24)
D = ctypes.c_double


def lib():
    d = pathlib.Path('/tmp/fq/proj'); d.mkdir(parents=True, exist_ok=True); so = d / f'{EA}.so'
    if not so.exists():
        show = lambda p: subprocess.run(['git', 'show', f'{EA}:{p}'], cwd=HERE, capture_output=True, text=True, check=True).stdout
        (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n')
        (d / 'BotGatherProjection.h').write_text(show('src/server/game/Bots/BotGatherProjection.h')); (d / 'project.cpp').write_text(show('docs/evidence/i1903fi/project.cpp'))
        subprocess.run(['g++', '-std=c++20', '-O2', '-shared', '-fPIC', f'-I{d}', str(d / 'project.cpp'), '-o', str(so)], check=True)
    l = ctypes.CDLL(str(so)); l.project.argtypes = [ctypes.c_int, ctypes.POINTER(D), ctypes.c_int, ctypes.POINTER(D), D, D, D, ctypes.c_int, D, D, D] + [ctypes.POINTER(D)] * 3
    return l


LIB = lib(); MAX = [1.465e6, 1.089e6, 1.05e6, 1.01e6, 1.146e6]; MARGIN = 1.5; HPM = 1.4657e6


def lives(cr, m, pools, draw, rows):
    """cr: [health, entry, already fighting]; rows: entry -> tank rate, others' rate, spike, seconds to the first spike, at the level."""
    t = [x for h, e, old in cr for x in (h, e, rows[e][0], rows[e][1], rows[e][2], 0, 0 if old else rows[e][3], old)]
    b = [x for i, p in enumerate(pools) for x in (i == 0, MAX[i] * p / HPM, MAX[i], m['rt'] * 1.15 if i == 0 else m['ro'] / 4, 1.0)]; k, s, l = D(), D(), D()
    LIB.project(len(cr), (D * len(t))(*t), len(pools), (D * len(b))(*b), draw, m['d1'], m['a'], 0, 1.0, .5, m['heal'], k, s, l)
    return k.value >= 0 and s.value < 0


def swap(src, *pairs):
    for a, b in pairs:
        assert src.count(a) == 1, (src.count(a), a); src = src.replace(a, b)
    return src


def boost(t, stand, burst):
    s = t - stand if stand is not None else -1
    return (1.3 if 0 <= s < 40 else 1.0) * (2 / 1.34 if burst and 0 <= s < 20 else 1.0)


def first():
    """i1903ex's simulation of route pulls 1-12."""
    dt = EV / 'i1903dt'; sys.path.insert(0, str(dt)); os.chdir(dt)
    stub = types.ModuleType('load'); stub.load = lambda *a: {}; stub.json, stub.sqlite3, stub.collections, stub.st, stub.pickle = json, sqlite3, collections, st, pickle; sys.modules['load'] = stub
    src = swap((EV / 'i1903ex/overlap_sim.py').read_text().split("if __name__ == '__main__':")[0],
               ('[[c[0], c[1], 0] for c in fighting]', '[[c[0], c[1], 0, 1] for c in fighting]'), ('[list(c[:2]) + [0] for c in fighting]', '[list(c[:2]) + [0, 1] for c in fighting]'),
               ("[[c[0], HP[c[0]], m['draw']] for u in group", '[[c[0], HP[c[0]], 0] for u in group'), ('hit(fighting, rate(fighting, m) * .5)', "hit(fighting, rate(fighting, m) * boost(t, first and first + m['draw'], 1) * .5)"))
    X = types.ModuleType('overlap_sim'); X.__file__ = str(EV / 'i1903ex/overlap_sim.py'); X.boost = boost; exec(compile(src, 'overlap_sim', 'exec'), X.__dict__); return X


def second():
    """i1903fl's simulation of route pulls 16-27."""
    src = swap((EV / 'i1903fl/second_sim.py').read_text().split("if __name__ == '__main__':")[0],
               ("hit(fight, rate(len(fight), m) * .5); low", "hit(fight, rate(len(fight), m) * boost(t, stand20, 0) * .5); low"), ("for u in take: left.remove(u)", "for u in take: left.remove(u)\n                if stand20 is None and any(u['n'] == 20 for u in take): stand20 = t + walk + 7"),
               ("coming = None; since = 0.0;", "coming = None; since = 0.0; stand20 = None;"))
    S = types.ModuleType('second_sim'); S.__file__ = str(EV / 'i1903fl/second_sim.py'); S.boost = boost; exec(compile(src, 'second_sim', 'exec'), S.__dict__); return S


X, S = first(), second()
X0 = {k: dict(getattr(X, k)) for k in ('HP', 'RT', 'RO', 'SPK')}; S0 = {k: dict(getattr(S, k)) for k in ('HP', 'RT', 'RO', 'LOGGED', 'OLD')}; SPROJECT = S.project
FROM = {245855: 9.8}


def scale(level, walk, model):
    f = F(level); X.YD_S = S.YD_S = walk
    for M, base in ((X, X0), (S, S0)):
        for k, d in base.items(): getattr(M, k).update({e: v * f for e, v in d.items()})
    rx = {e: (X.RT[e], X.RO[e], X.SPK.get(e) or 10 * X.RO[e], FROM.get(e, 0)) for e in X.RT}
    def px(cr, m, pools, draw): return None if lives([(c[1], c[0], len(c) > 3) for c in cr if c[1] > 0], m, pools, draw / MARGIN if draw else m['draw'], rx) else (0, 'x')
    def ps(cr, m, pools, draw):
        rows = {c[0]: (S.RT[c[0]], S.RO[c[0]], S.SPK[c[0]], 0) for c in cr}
        return lives([(c[1], c[0], not draw and not c[2]) for c in cr if c[1] > 0], m, pools, draw / MARGIN if draw else m['draw'], rows)
    X.project = px; S.project = SPROJECT if model == 'fl' else ps


# Seconds at +24 (least, most likely, most) and whether they grow with the enemies' health; i1903fl's projection.py and i1903ff.
T = {'to The Hoardmonger': (153, 210, 338, 0), 'The Hoardmonger': (225, 237, 296, 1), 'walk to route pull 16': (12, 20, 24, 0), 'to Sentinel of Winter': (20, 28, 67, 0), 'Sentinel of Winter': (184, 223, 280, 1),
     'to route pull 23': (26, 31, 41, 0), 'to Nanea': (15, 20, 40, 0), 'to Nalorakk': (25, 28, 39, 0), 'Nalorakk': (188, 222, 278, 1)}
ORDER = ['route pulls 1-12', 'to The Hoardmonger', 'The Hoardmonger', 'walk to route pull 16', 'route pulls 16-21', 'to Sentinel of Winter', 'Sentinel of Winter', 'to route pull 23', 'route pulls 23-27', 'to Nanea', 'Nanea', 'to Nalorakk', 'Nalorakk']
HEALS = (204, 245, 290)
NANEA_SAVES = 4.7   # her intro runs while the last pack dies: 8.7 s of leftover allowed instead of Bot.Dungeon.WalkOnLeftoverSeconds = 4


def party(level, i, walk=8.1, bosses=False, model='fi', walks=None, overlap=1):
    """The parts of draw i at the level. walks: seconds a part without a fight saves (walk_sim.py). bosses: Nanea's intro starts while the last pack dies. overlap: 1 both stretches, 2 the first only (what the merged code did: the carry's list was never emptied), 0 none."""
    scale(level, walk, model); f = F(level); rnd = random.Random(f'1903-{i}'); m = {k: rnd.choice(v) for k, v in S.DEC.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3; m['heal'] = HEALS[i % 3] * 1e3; p = rnd.uniform(.75, 1); r = {}
    for k, (a, c, b, grows) in T.items(): r[k] = rnd.triangular(a, b, c) * (f ** p if grows else 1)
    r['route pulls 1-12'] = X.play(m, 'new', int(overlap > 0), 1, ahead=2)[0]
    if level < 20: r['to The Hoardmonger'] += 38 * f
    r['route pulls 16-21'] = S.play(m, range(16, 22), (4242, -5284), 1, 1, 1, 19, overlap=overlap == 1)[0]; r['route pulls 23-27'] = S.play(m, range(23, 28), (4528, -4906), 1, 1, 1, None, overlap=overlap == 1)[0]
    r['Nanea'] = 65.27e6 * f / m['d1']
    for k, s in (walks or {}).items(): r[k] = max(0, r[k] - s)
    if bosses:
        r['to Nanea'] -= NANEA_SAVES
    return r


q = lambda v, x: sorted(v)[int(x * (len(v) - 1))]
def job(a): return party(*a[:2], **a[2])


def table(levels, n, **kw):
    cost = arg('--deaths', 35)
    with mp.Pool() as pool: R = pool.map(job, [(l, i, kw) for l in levels for i in range(n)], chunksize=4)
    out = {}
    print('| level | factor | key, median (10-90%), s | The Hoardmonger dead | in time: no death | 1 | 2 | 3 | median with 3 |\n|---|---|---|---|---|---|---|---|---|')
    for j, l in enumerate(levels):
        P = R[j * n:(j + 1) * n]; k = [sum(p.values()) for p in P]; h = [sum(p[x] for x in ORDER[:3]) for p in P]; out[l] = P
        print(f'| +{l} | {F(l):.2f} | {q(k, .5):.0f} ({q(k, .1):.0f}-{q(k, .9):.0f}) | {q(h, .5):.0f} | ' + ' | '.join(f'{100 * sum(x + cost * d <= LIMIT for x in k) / n:.0f}%' for d in range(4)) + f' | {q(k, .5) + 3 * cost:.0f} |', flush=True)
    for d in range(4):
        med = max((l for l in levels if q([sum(p.values()) for p in out[l]], .5) + d * cost <= LIMIT), default=None); nine = max((l for l in levels if sum(sum(p.values()) + d * cost <= LIMIT for p in out[l]) >= .9 * n), default=None)
        print(f'{d} deaths: the median is in time up to {"+" + str(med) if med else "none"}, nine draws of ten up to {"+" + str(nine) if nine else "none"}')
    return out


if __name__ == '__main__':
    levels = [int(x) for x in arg('--levels', ','.join(map(str, range(15, 26)))).split(',')]; n = arg('--samples', 200)
    sys.path.insert(0, str(HERE)); walks = None
    if '--walks' in sys.argv: walks = json.loads((HERE / 'walks.json').read_text())
    out = table(levels, n, walk=arg('--walk', 8.1), bosses='--bosses' in sys.argv, model=arg('--model', 'fi'), walks=walks, overlap=arg('--overlap', 1))
    print('\nparts, median s\n| part | ' + ' | '.join(f'+{l}' for l in levels) + ' |\n|---|' + '---|' * len(levels))
    for k in ORDER: print(f'| {k} | ' + ' | '.join(f'{q([p[k] for p in out[l]], .5):.0f}' for l in levels) + ' |')
