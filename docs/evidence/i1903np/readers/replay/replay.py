"""replay.py: the base's projection and the tree's over every recorded gather, with the creatures it met at the seconds they came: the chance of a death against what happened.
`--fit`: TANK_DEATHS and OTHER_DEATHS by maximum likelihood. `--rows`: one line a gather."""
import collections as C, ctypes, math, pickle, statistics as st, subprocess, sys
from pathlib import Path
from fights import W
TREE = Path('/home/accoleon/wowmidnight/stacks/active/i1903np/tree'); SRC = TREE / 'src/server/game/Bots'; D = ctypes.c_double
SEED = {241808: (122700, 0), 241809: (37504, 0), 241812: (311647, 310558), 241813: (87965, 17949), 241814: (49563, 0), 241816: (78086, 104253), 241869: (199463, 74598), 241872: (95172, 0), 241874: (72013, 1395), 241876: (99283, 60603), 241911: (100943, 154286),
        245139: (28319, 0), 245143: (172222, 0), 245145: (117140, 0), 245146: (178794, 180103), 245148: (74666, 0), 245190: (92960, 0), 245752: (78086, 104253), 245855: (163490, 153689), 246404: (192633, 240211), 250478: (104463, 341486), 272074: (151262, 494027)}
SQUALL = 250478   # it comes with the others, is not struck and leaves by itself: no creature the party has to kill
BOSS = {241812, 246404, 244100, 244759, 244889, 248666}
# kits.py's rows. The tank: raw over the entry rows, health lost over them, own healing of the rows' damage and of the party's, of its health a second, spread
KIT = {'Blood before': (.60, .41, .27, .052, 0, .92), 'Blood': (.66, .30, .31, .052, 0, .80), 'Brewmaster': (1.60, .33, .30, .041, 0, .58), 'Blood log': (.66, .26, .32, .025, 0, 1.24), 'Brewmaster log': (1.25, .48, .30, .038, 0, .56)}
# the healer: healing a second of its maximum health; what the members beside the tank lose over the rows, and the spread of it less their healing. before: i1903ks and i1903ky, the Holy Paladin and the Blood Death Knight before their spells were corrected
HEALER = {'Blood before': (.15, .94, 1.5), 'Blood': (.25, .64, 1.59), 'Brewmaster': (.27, .70, 1.0), 'Blood log': (.27, .76, 1.14), 'Brewmaster log': (.40, .94, .99)}
NEW = {'KIT': {'Blood': (.55, .22, .28, .020, 0, 1.15)}, 'HEALER': {'Blood': (.25, .64, 1.22), 'Brewmaster': (.27, .75, .99), 'Blood before': (.15, 1.07, 1.53), 'Blood log': (.27, .75, 1.12), 'Brewmaster log': (.40, 1.28, .89)}, 'SEED': {241816: (78086, 80000), 245752: (78086, 80000)}}   # 2026_12_29_10's rows
def rows(new):
    """the rows of the base (False) or of the tree"""
    for t, name in ((KIT, 'KIT'), (HEALER, 'HEALER'), (SEED, 'SEED')): t.clear(); t.update(OLD[name]); t.update(NEW[name] if new else {})
OLD = {'KIT': dict(KIT), 'HEALER': dict(HEALER), 'SEED': dict(SEED)}
def of(f): return f['spec'] + (' log' if f['src'] == 'ref' else ' before' if f['spec'] == 'Blood' and f['src'] not in ('kt', 'mj', 'nb') else '')
# the seconds of the logs in which a boss fights
BOSS_AT = {'nMqTCFLx9XH31vG6#14': [(236, 500), (846, 884), (1436, 1564)], '26582959': [(180, 330), (789, 900), (1301, 1646)]}
def clean(f): return usable(f) and (f['src'] != 'ref' or not any(a < f['at'] + f['fight_s'] and b > f['at'] for a, b in BOSS_AT[f['run']]))
mult = lambda k: 1.07 ** max(min(k, 10) - 1, 0) * 1.1 ** max(k - 10, 0)
def build(name, header, *flags):
    d = Path(W) / 'lib' / name; d.mkdir(parents=True, exist_ok=True)
    for h in ('BotGatherCasts.h', 'BotEnrageRules.h'): (d / h).write_text((SRC / h).read_text())
    (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n'); (d / 'BotGatherProjection.h').write_text(header)
    subprocess.run(['g++',*(['-DSHIELD'] if 'struct Shield' in header else []), '-std=c++20', '-O2', '-shared', '-fPIC', *flags, f'-I{d}', str(Path(__file__).parent / 'project.cpp'), '-o', str(d / 'p.so')], check=True); L = ctypes.CDLL(str(d / 'p.so')); L.project.restype = D; return L
def cut(path):
    """the header with the chances of a death counted up to second CUT_SEC only: a gather another pull was brought to is judged on the seconds it had"""
    h = path.read_text(); a = 'DeathsPerSec(body, loss[i], answered, deviation, others) * SIM_STEP_SEC;'; assert h.count(a) == 1
    return h.replace(a, a[:-1] + ' * (t <= CUT_SEC);').replace('namespace BotGatherProjection\n{', 'namespace BotGatherProjection\n{\n    inline double CUT_SEC = 1e9;', 1)
def libs():
    new = cut(SRC / 'BotGatherProjection.h')
    for c in ('TANK_DEATHS', 'OTHER_DEATHS'): assert new.count(f'constexpr double {c}') == 1; new = new.replace(f'constexpr double {c}', f'inline double {c}')
    L = build('base', cut(Path(W) / 'base.h').replace('constexpr double TANK_DEATHS', 'inline double TANK_DEATHS').replace('constexpr double OTHER_DEATHS', 'inline double OTHER_DEATHS'), '-DKIT'), build('tree', new, '-DKIT'); L[1].constants.argtypes = [D] * 2; return L
F = [f for s in 'nb mj'.split() for f in pickle.load(open(f'{W}/f_{s}.pkl', 'rb'))]
_h = C.defaultdict(list)
for f in F:
    for l in f['life'].values():
        if l[4] and l[0] > .5: _h[f['src'] == 'ref', l[2]].append(l[3] / mult(f['level']) * mult(24))
HP = {k: st.median(v) for k, v in _h.items() if len(v) >= 2}
def usable(f): return not f['boss'] and 2 <= sum(l[2] in SEED for l in f['life'].values()) and not any(l[2] in BOSS for l in f['life'].values()) and (f['src'] != 'ref' or len(f['life']) >= 3)
# the logs' own rates a creature-second at +24 (on the tank over the raw share), in gathers without a boss, blended with the stored row by the row's weight of 60 s
LOGROW = {}
for _r in {f['run'] for f in F if f['src'] == 'ref'}:
    _t = C.defaultdict(lambda: [0.0, 0.0, 0.0])
    for f in F:
        if f['run'] != _r or not clean(f): continue
        for l in f['life'].values(): _t[l[2]][0] += max(0, min(len(f['t_raw']), l[1]) - max(0, l[0]))
        for e in {l[2] for l in f['life'].values()}: _t[e][1] += f['hits'][e] / KIT[of(f)][0]; _t[e][2] += f['o_hits'][e]
    LOGROW[_r] = {e: ((v[1] + 60 * SEED[e][0]) / (v[0] + 60), (v[2] + 60 * SEED[e][1]) / (v[0] + 60)) for e, v in _t.items() if e in SEED}
def rate(f, e): return LOGROW[f['run']].get(e, SEED[e]) if f['src'] == 'ref' else SEED[e]
def targets(f):
    k = mult(f['level']) / mult(24); log = f['src'] == 'ref'; out = []; end = f['fight_s'] if log else f['o']['fight_s']
    for a, b, e, dealt, dead in f['life'].values():
        if e not in SEED or b < 0 or a > end or (e == SQUALL and not dealt): continue
        full = HP.get((log, e)) or HP.get((not log, e)) or 25e6; out.append((min(dealt, full * k) if a < 0 and dead else full * k, e, rate(f, e)[0] * k, rate(f, e)[1] * k, max(0.0, a), float(a < 0)))
    for left, e in f.get('beside', []):
        if e in SEED: out.append((left, e, rate(f, e)[0] * k, rate(f, e)[1] * k, 0.0, 1.0))
    return sorted(out, key=lambda x: x[4])
def ready(f):
    """the log's party: its major cooldowns are ready 100 s after the last gather's first contact"""
    at = [g['at'] for g in F if g['run'] == f['run'] and g['src'] == 'ref' and g['at'] < f['at'] and len(g['life']) >= 3]; return 1.0 if not at or f['at'] - at[-1] >= 100 else 0.0
def heal(f):
    v = [a + b for a, b in zip(f['o_heal'], f['t_ext_heal'])]; return max((sum(v[i:i + 20]) / 20 for i in range(max(1, len(v) - 19))), default=0)
REFHEAL = {r: max(heal(f) for f in F if f['run'] == r and f['src'] == 'ref') for r in {f['run'] for f in F if f['src'] == 'ref'}}
def project(L, f, T=None, kit=None, new=True):
    T = T or targets(f); log = f['src'] == 'ref'; K = kit or KIT[of(f)]; H = HEALER[of(f)]
    draw = max(13.0 if not log else 4.0, max(t[4] for t in T if not t[5]) + 4 if any(not t[5] for t in T) else 0)
    if log:
        d1, a = {'Blood': (1.23e6, .52), 'Brewmaster': (2.05e6, .33)}[f['spec']]; R = ready(f); p = [draw, d1, a, float(f['seq'] == 1), .5, R, REFHEAL[f['run']], R]; pools = [1.75e6 if f['spec'] == 'Blood' else 1.6e6] + [1.07e6] * 4; oth = 1.10; own = (1.0, 1.0)
    else:
        d = f['d']; p = [draw, d['d1'], d['aoe_exp'], float(d['lust']), .5 / 3 * (3 if f['spec'] == 'Brewmaster' or f['src'] in ('mj', 'nb') else 1), d['burst_ready'], d['party_heal'], d['group_ready']]; pools = [f['maxhp'].get('t', 1.45e6)] + [v[2] or 1.0e6 for m, v in f['by'].items() if m[0] != 't']; oth = d['other_reach']; own = (d.get('tank_own', 1.0), d['other_own'])
    b = [1.0, pools[0], K[1] if new else (.37 if log else f['d']['tank_reach']), 1.0 if new else own[0], *K[2:6], 0.0]
    if new: p[6] = H[0] * 1.05e6; oth = H[1]
    if f['src'] == 'mj' and kit is None:   # the party's learned model as the decision had it, moved as the rows are moved
        d = f['d']; t = SEED[241816][1] < 1e5; base = OLD['HEALER'][of(f)]; p[6] = d['party_heal']; oth = d['other_reach'] * H[1] / base[1] * (1.09 if t and f['spec'] == 'Blood' else 1.0)
        b[2] = min(d['tank_reach'], K[1]); b[4] = d['tank_heal_taken'] * K[2] / OLD['KIT'][of(f)][2]
    if f['src'] == 'nb' and kit is None:
        d = f['d']; p[6] = d['party_heal']; oth = d['other_reach']; b[2] = d['tank_reach']; b[4] = d['tank_heal_taken']; b[5] = d['tank_heal_dealt']; b[7] = d['tank_spread']
    for q in pools[1:]: b += [0.0, q, oth / 4, own[1], 0, 0, 0, H[2], 0]
    p.append(mult(f['level']) / mult(24)); t = [y for x in T for y in x]; o = (D * 5)(); a = lambda v: (D * len(v))(*v)
    return L.project(len(T), a(t), len(b) // 9, a(b), a(p), o), list(o)
def seen(L, f):
    """the chance over the seconds the gather had: one another pull was brought to goes on in the next gather's row"""
    L.cut_at.argtypes = [D]; L.cut_at(f['o']['fight_s'] if f['src'] != 'ref' and f['o']['outcome'] == 'overlapped' else 1e9); r = project(L, f); L.cut_at(1e9); return r
def died(f): return bool(f['deaths'])
def judged(f): return clean(f) and (f['src'] == 'ref' or f['o']['outcome'] != 'reset' or died(f))
def beside(f): return bool(f.get('beside') or (f['d'] or {}).get('beside'))
def limit(f, i=2): return .32 if beside(f) else .40
def fit(L, Y):
    """the constants by coordinate search: a gather's likelihood is that of its first death, and of whose it was"""
    if True:
        L.constants(1.0, 1.0); X = []
        for f in Y:
            o = seen(L, f)[1]; X.append((min(o[0], 1e4), min(o[1], 1e4), None if not f['deaths'] else f['deaths'][0][1] == 't'))
        def ll(kt, ko):
            s = 0.0
            for t, o, d in X:
                a, b = kt * t, ko * o; s += -(a + b) if d is None else math.log(max(1e-12, 1 - math.exp(-(a + b)))) + math.log(max(1e-12, (a if d else b) / max(1e-12, a + b)))
            return s
        kt, ko = 4.0, .5
        for step in (2, 1.4, 1.15, 1.05):
            for _ in range(12):
                n = max(((kt * x, ko * y) for x in (1 / step, 1, step) for y in (1 / step, 1, step)), key=lambda k: ll(*k))
                if n == (kt, ko): break
                kt, ko = n
        return f'loglik {ll(kt, ko):.1f} TANK {kt:.2f} OTHER {ko:.2f}'
if __name__ == '__main__':
    base, tree = libs(); J = [f for f in F if judged(f)]
    if '--fit' in sys.argv:
        rows('base' not in sys.argv)
        for pick in (None, 'Blood', 'Brewmaster', 'first half', 'second half'):
            Y = [f for i, f in enumerate(J) if f['src'] != 'ref' and (pick is None or f['spec'] == pick or (pick.endswith('half') and (i % 2 == 0) == (pick[0] == 'f')))]; print(pick or 'all', len(Y), fit(tree, Y))
        sys.exit()
    if '--set' in sys.argv: tree.constants(*map(float, sys.argv[sys.argv.index('--set') + 1].split(',')))
    G = C.defaultdict(list)
    for f in J:
        rows(False); b, bo = project(base, f); bs = seen(base, f)[0]; rows(True); n, no = project(tree, f); ns = seen(tree, f)[0]; G[f['spec'], 'log' if f['src'] == 'ref' else f['src'], f['level']].append((f, b, n, bs, ns))
        if '--rows' in sys.argv or ('--ref' in sys.argv and f['src'] == 'ref') or ('--kt' in sys.argv and f['src'] == 'kt'): print(f['spec'], f['src'], f['level'], f"at {f['at']:.0f}s creatures {len(targets(f))} | base {b:.2f} kill {bo[2]:.0f} | tree {n:.2f} (tank {no[0]:.2f} others {no[1]:.2f}) kill {no[2]:.0f} | died {[(round(d[0]), d[1]) for d in f['deaths'][:2]]} fought {f['fight_s'] if f['src'] == 'ref' else f['o']['fight_s']:.0f}s stored {'' if f['d'] is None else round(f['d']['proj_death_chance'], 2)}")
    print('group | gathers, with a death | expected deaths base, tree | right calls base, tree | Brier base, tree'); T = [0] * 7
    for k, v in sorted(G.items()):
        n = len(v); dd = sum(died(x[0]) for x in v); right = lambda i: sum((x[i] <= limit(x[0], i)) != died(x[0]) for x in v); br = lambda i: sum((x[i + 2] - died(x[0])) ** 2 for x in v)
        print(*k, '|', n, dd, '|', *(f'{sum(x[i] for x in v):.1f}' for i in (3, 4)), '|', right(1), right(2), '|', *(f'{br(i) / n:.3f}' for i in (1, 2)))
        if k[1] != 'log': T = [a + b for a, b in zip(T, (n, dd, sum(x[3] for x in v), sum(x[4] for x in v), right(1), right(2), 0))]
    A = [x for v in G.values() for x in v if x[0]['src'] != 'ref']
    def buckets(n, A):
        print(n); 
        for a, b in ((0, .1), (.1, .2), (.2, .3), (.3, .4), (.4, .55), (.55, 1.01)):
            print(f'  chance {a:.2f} to {min(b, 1):.2f} | ' + ' | '.join(f'{w}: {len(q)} gathers, {sum(x[i] for x in q):.1f} expected, {sum(died(x[0]) for x in q)} with a death' for w, i in (('base', 3), ('tree', 4)) for q in [[x for x in A if a <= x[i] < b]]))
    buckets('all of ours', A); buckets('i1903mj', [x for x in A if x[0]['src'] == 'mj'])
    print('with a death: refused by the base', sum(x[1] > limit(x[0]) for x in A if died(x[0])), 'by the tree', sum(x[2] > limit(x[0]) for x in A if died(x[0])), 'of', sum(died(x[0]) for x in A))
    print('all of ours', T[:2], f'expected {T[2]:.1f} {T[3]:.1f}, right {T[4]} {T[5]} = {T[4] / T[0]:.2f} {T[5] / T[0]:.2f}')
