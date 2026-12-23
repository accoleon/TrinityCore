"""replay.py: a projection over the recorded gathers with the creatures each met at the seconds they came. Rows and kits: what the slice's database holds.
measured(f): the mean square of each member's loss less its healing over 5 s, of its maximum health: what the chance is made of, read from the recording."""
import collections as C, ctypes, math, os, pickle, subprocess, sys
from pathlib import Path
from fights import W
TREE = Path('/home/accoleon/wowmidnight/stacks/active/i1903nv/tree'); SRC = TREE / 'src/server/game/Bots'; D = ctypes.c_double
# (tank, others, spike) a creature at +24
SEED = {241808: (122700, 0, 0), 241809: (37504, 0, 0), 241813: (87965, 17949, 418e3), 241814: (49563, 0, 313e3), 241816: (78086, 55000, 1071e3), 241869: (199463, 74598, 745e3), 241872: (95172, 0, 0), 241874: (72013, 1395, 96e3), 241876: (99283, 60603, 635e3), 241911: (100943, 154286, 530e3),
        245139: (28319, 0, 242e3), 245143: (172222, 0, 0), 245145: (117140, 0, 0), 245146: (178794, 180103, 1012e3), 245148: (74666, 0, 0), 245190: (92960, 0, 0), 245752: (78086, 55000, 999e3), 245855: (163490, 153689, 1268e3), 250478: (104463, 341486, 808e3), 272074: (151262, 494027, 0)}
SQUALL = 250478; BOSS = {241812, 246404, 244100, 244759, 244889, 248666}
mult = lambda k: 1.07 ** max(min(k, 10) - 1, 0) * 1.1 ** max(k - 10, 0)
def lib(name, ref=None, sub=()):
    """the header of git \a ref (None: the working tree) with its constants open and the sums counted to CUT_SEC"""
    d = Path(W) / 'lib' / name; d.mkdir(parents=True, exist_ok=True)
    get = lambda h: subprocess.run(['git', '-C', str(TREE), 'show', f'{ref}:src/server/game/Bots/{h}'], capture_output=True, text=True, check=True).stdout if ref else (SRC / h).read_text()
    for h in ('BotGatherCasts.h', 'BotEnrageRules.h'): (d / h).write_text(get(h))
    h = get('BotGatherProjection.h'); a = 'others) * SIM_STEP_SEC;'; assert h.count(a) == 1
    h = h.replace(a, a[:-1] + ' * (t <= CUT_SEC);').replace('    constexpr double FOCUS_SHARE', '    inline double CUT_SEC = 1e9;\n    constexpr double FOCUS_SHARE', 1)
    for c in ('TANK_DEATHS', 'OTHER_DEATHS', 'POOL_FLOOR', 'POOL_DEFICIT'): assert h.count(f'constexpr double {c} ') == 1; h = h.replace(f'constexpr double {c} ', f'inline double {c} ')
    for a, b in sub: assert a in h, a; h = h.replace(a, b)
    (d / 'BotGatherProjection.h').write_text(h); (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
    subprocess.run(['g++', '-std=c++20', '-O2', '-shared', '-fPIC', '-fno-gnu-unique', *(['-DSLOPE'] if 'ReachSlope' in h else []), f'-I{d}', str(Path(__file__).parent / 'project.cpp'), '-o', str(d / 'p.so')], check=True)
    L = ctypes.CDLL(str(d / 'p.so')); L.project.restype = D; L.constants.argtypes = [D] * 4; L.cut_at.argtypes = [D]; return L
def load(*sets):
    out = [f for s in sets for f in pickle.load(open(f'{W}/f_{s}.pkl', 'rb'))]
    return [f for f in out if not f['boss'] and 2 <= sum(l[2] in SEED for l in f['life'].values()) and not any(l[2] in BOSS for l in f['life'].values()) and 'tank_spread' in f['d']]
HP = {}; SLOPE = 3.0
def health(F):
    h = C.defaultdict(list)
    for f in F:
        for l in f['life'].values():
            if l[4] and l[0] > .5: h[l[2]].append(l[3] / mult(f['level']) * mult(24))
    for k, v in h.items(): HP[k] = sorted(v)[len(v) // 2]
def targets(f, seed=None):
    S = seed or SEED; k = mult(f['level']) / mult(24); out = []
    for a, b, e, dealt, dead in f['life'].values():
        if e not in S or b < 0 or a > f['o']['fight_s'] or (e == SQUALL and not dealt): continue
        full = HP.get(e, 25e6) * k; out.append([min(dealt, full) if a < 0 and dead else full, e, S[e][0] * k, S[e][1] * k, S[e][2] * k, max(0.0, a), float(a < 0), 0.0])
    return sorted(out, key=lambda x: x[5])
def arr(v): return (D * len(v))(*v)
def project(L, f, T=None, cut=True, **over):
    T = T or targets(f); d = {**f['d'], **over}; drawn = [t[5] for t in T if not t[6]]
    draw = max(13.0, max(drawn) + 4) if drawn else 0.0
    p = [draw, d['d1'], d['aoe_exp'], float(d['lust']), .5, d['burst_ready'], d['party_heal'], mult(f['level']) / mult(24), 5.0, SLOPE]
    b = [1.0, f['maxhp'].get('t', 1.75e6)] + [f['maxhp'].get('t', 1.75e6), d['tank_reach'], 1.0, d['tank_heal_taken'], d['tank_heal_dealt'], d['tank_heal_health'], d['tank_spread']]
    for m, v in f['by'].items():
        if m[0] != 't': q = v[2] or 1.0e6; b += [0.0, q, q, d['other_reach'] / 4, d['other_own'], 0, 0, 0, d['other_spread']]
    L.cut_at(until(f) if cut else 1e9); o = (D * 8)(); x = L.project(len(T), arr([y for t in T for y in t]), len(b) // 9, arr(b), arr(p), o); L.cut_at(1e9); return x, list(o)
# killed by one blow that a member steps out of or that went to it for want of threat: no matter of the gather's size
MECHANIC = {(245148, 1247030), (245145, 1246847), (241869, 1240280), (241813, 0), (241816, 0), (241808, 0), (245855, 0)}
def event(f):
    """(second, 't' or 'o', whether the projection has it to answer for): the first time a member's health reaches nothing, a death or a save"""
    e = sorted(x for x in f['deaths'] + f['saved'] if x[0] >= 0)
    return (e[0][0], 't' if e[0][1] == 't' else 'o', e[0][1] == 't' or tuple(e[0][2:4]) not in MECHANIC) if e else None
def until(f):
    e = event(f); return e[0] if e else f['o']['fight_s']
def measured(f):
    """of the tank and (mean) of another member: the seconds' sum of the square of its loss less healing over 5 s beyond none, of its maximum health; and the losses a second"""
    n = int(until(f)); tank = 0.0; oth = 0.0; lost = [0.0, 0.0]
    for m, (l, h, q) in f['by'].items():
        q = q or (1.75e6 if m[0] == 't' else 1.0e6); s = 0.0
        for i in range(4, n):
            x = sum(l[i - 4:i + 1]) / 5 - sum(h[i - 4:i + 1]) / 5
            if x > 0: s += (x / q) ** 2
        lost[m[0] != 't'] += sum(l[:n]) / max(n, 1)
        if m[0] == 't': tank += s
        else: oth += s / (len(f['by']) - 1)
    return tank, oth, lost
def band(n): return '1-4' if n < 5 else '5-7' if n < 8 else '8-11' if n < 12 else '12+'
def size(f): return sum(1 for t in targets(f) if t[1] != SQUALL)
def judged(f): return f['o']['outcome'] != 'reset' or bool(f['deaths'])
