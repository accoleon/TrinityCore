"""What the enemy forces lane (BotForcesRules.h) does when a route pull's creatures give nothing: which packs it fetches, before which stop, at what cost.

Every route pull in turn is gone when the party stands at its place. The rules are the server's own header; fight seconds are the server's projection
(BotGatherProjection.h through ../i1903fq/levels.py) on the median learned values of our +24 parties; the walks are the navmesh's (../i1903fx/clear.py, 1 yd cells).
Not in it: the walks of the Heart of Rage (straight lines; every pack there is on the route), and closed doors (a pack never comes before its own part anyway).
usage: uv run --no-project --with numpy python3 fetch.py [--level 20] [--creature]"""
import ctypes, heapq, json, math, os, pathlib, re, statistics as st, subprocess, sys
HERE = pathlib.Path(__file__).resolve().parent; EV = HERE.parent; LEVEL = int(sys.argv[sys.argv.index('--level') + 1]) if '--level' in sys.argv else 24
sys.path.insert(0, str(EV / 'i1903fq')); ARGV, sys.argv = sys.argv, sys.argv[:1]
import levels as L
NEED = 729; SPEED = 7.0; LEG = 350.0; JOIN = 60.0; D = ctypes.c_double; BOSS = {241812: (4251.6, -5241.6, 109.3), 244100: (4587.8, -5210.6, 52.4), 246404: (4998.9, -4852.4, -23.3)}
FC = {241809: 0, 241808: 8, 241813: 5, 241814: 7, 241816: 7, 241869: 28, 241872: 9, 241874: 5, 241876: 7, 241911: 7, 250478: 50, 245139: 7, 245143: 5, 245145: 6, 245190: 5, 245146: 25, 245855: 25, 244889: 35}
SP = {int(p[0]): (int(p[1]), *map(float, p[3:6]), int(p[8])) for p in (l.rstrip('\n').split('\t') for l in open(HERE / 'spawns.tsv')) if p[0].isdigit()}
DEC = L.S.DEC; M = {k: st.median(v) for k, v in DEC.items()}; M['d1'] *= 1e3; M['cap'] *= 1e3; M['heal'] = 245e3
L.scale(LEVEL, 8.1, 'fi'); HP = {**L.X.HP, **L.S.HP, 244889: 65.27e6 * L.F(LEVEL)}
ROWS = {e: (L.S.RT[e], L.S.RO[e], L.S.SPK[e], 0) for e in L.S.RT} | {e: (L.X.RT[e], L.X.RO[e], L.X.SPK.get(e) or 10 * L.X.RO[e], L.FROM.get(e, 0)) for e in L.X.RT}


def rules():
    d = pathlib.Path('/tmp/gr-rules'); d.mkdir(exist_ok=True); so = d / 'plan.so'
    (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n')
    subprocess.run(['g++', '-std=c++20', '-O2', '-shared', '-fPIC', f'-I{d}', f'-I{EV.parent.parent}/src/server/game/Bots', str(HERE / 'plan.cpp'), '-o', str(so)], check=True)
    return ctypes.CDLL(str(so))


R = rules()


def fight(ids):
    """The projected seconds and whether every member lives, and the seconds of healing the creatures' damage takes."""
    t = [x for i in ids for e in (SP[i][0],) if e in ROWS for x in (HP[e], e, *ROWS[e][:3], 0, ROWS[e][3], 0)]; n = len(t) // 8
    if not n: return 20.0, True, 0.0
    b = [x for i in range(5) for x in (i == 0, L.MAX[i], L.MAX[i], M['rt'] * 1.15 if i == 0 else M['ro'] / 4, 1.0)]; k, s, l = D(), D(), D()
    L.LIB.project(n, (D * len(t))(*t), 5, (D * len(b))(*b), M['draw'], M['d1'], M['a'], 0, 1.0, .5, M['heal'], k, s, l)
    lost = sum(HP[e] / M['d1'] * (ROWS[e][0] * M['rt'] + ROWS[e][1] * M['ro']) for i in ids for e in (SP[i][0],) if e in ROWS) / M['heal']
    return max(0, k.value), k.value >= 0 and s.value < 0, lost


def packs(ids):
    left = list(ids); out = []
    while left:
        s = [left.pop(0)]
        for a in s:
            for b in list(left):
                if math.dist(SP[a][1:3], SP[b][1:3]) <= 10 or (SP[a][4] and SP[a][4] == SP[b][4]): left.remove(b); s.append(b)
        out.append(s)
    return out


def ways(points):
    """The navmesh walk between every two points, kept in ways.json."""
    f = pathlib.Path('/tmp/gr-ways.json')
    if f.exists() and (w := json.loads(f.read_text()))['points'] == [list(p) for p in points]: return w['yd']
    sys.path.insert(0, str(EV / 'i1903fx')); os.chdir(EV / 'i1903fx'); import clear as C
    near = lambda p: min(((c, z) for c, zs in C.cells.items() if math.dist(c, p[:2]) < 5 for z in zs), key=lambda q: abs(q[1] - p[2]) + math.dist(q[0], p[:2]) / 10, default=None)
    N = [near(p) for p in points]; out = []
    for a in N:
        dist = {a: 0.0}; h = [(0.0, a)] if a else []
        while h:
            d, n = heapq.heappop(h)
            if d > dist[n]: continue
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    c = (n[0][0] + dx, n[0][1] + dy)
                    for z in C.cells.get(c, ()):
                        if abs(z - n[1]) <= 1.6 and d + math.hypot(dx, dy) < dist.get((c, z), 1e9): dist[(c, z)] = d + math.hypot(dx, dy); heapq.heappush(h, (dist[(c, z)], (c, z)))
        out.append([dist.get(b, -1) if a and b else -1 for b in N]); print('.', end='', file=sys.stderr, flush=True)
    f.write_text(json.dumps({'points': points, 'yd': out})); return out


def route(path):
    r = {}
    for l in open(path):
        if m := re.match(r'route keystone (\d+) spawn (\S+)(?: into (\d+))?', l): r[int(m[1])] = ([int(x) for x in m[2].split(',')], int(m[3] or 0))
    return r


SEC = lambda n: 0 if n <= 14 else 1 if n <= 22 else 2
PT = {i: SP[i][1:4] for i in SP}; KEYS = [i for i in SP if SP[i][1] < 4620 and SP[i][2] < -4950]; IDX = {i: k for k, i in enumerate(KEYS)}
for b in (241812, 244100): IDX[b] = len(KEYS) + (b == 244100)
W = ways([list(PT[i]) for i in KEYS] + [list(BOSS[241812]), list(BOSS[244100])])
def yd(a, b):
    if a in IDX and b in IDX: return W[IDX[a]][IDX[b]]
    if a in IDX or b in IDX: return -1.0
    p = lambda k: BOSS.get(k) or PT[k]
    return math.dist(p(a), p(b))
def f(ids): return sum(FC[SP[i][0]] for i in ids)


def plan(r, gone, here, after, at):
    """The lane's answer with the spawns `gone` missing, the party at spawn or boss `here`, the route pulls `after` still to come, the party in part `at` of the route."""
    on = {i for ids, _ in r.values() for i in ids}; have = f(on - set(gone)); short = max(0, NEED - have)
    stops, node = [], []
    for s, b in enumerate((241812, 244100, 246404)):
        for n in after:
            ids = [i for i in r[n][0] if i not in gone]
            if SEC(n) == s and ids and not r[n][1]: stops.append((s, 0)); node.append((ids[0], ids, n))
        if s >= at: stops.append((s, 1)); node.append((b, None, b))
    if not short: return 0, [], []
    alive = [i for i in SP if i not in gone and SP[i][0] != 244889 and not any(i in ids for n, (ids, _) in r.items() if n not in after)]
    flat = (ctypes.c_int * (2 * len(stops)))(*[x for s in stops for x in s]); places = [here] + [n[0] for n in node]; got = []; no = []
    for p in packs(alive):
        own = [i for i in p if i not in on]
        if not f(own): continue
        host = [k for k, n in enumerate(node) if n[1] and set(n[1]) & set(p)]; linked = len(own) < len(p)
        if linked and not host: no.append((own, 'beside_carried')); continue
        near = min((n for n in r), key=lambda n: min((yd(own[0], i) if yd(own[0], i) >= 0 else 1e9) for i in r[n][0])); q = places + [own[0]]
        way = (D * len(q) ** 2)(*[yd(a, b) for a in q for b in q]); sec, ok, lost = fight(own); j = []
        for k, n in enumerate(node):
            if n[1] and ((linked and k in host) or (not linked and 0 <= yd(n[0], own[0]) <= JOIN)):
                h = fight(n[1]); both = fight(n[1] + own); j += [k, max(0, both[0] - h[0]), both[1]]
        out = (D * 7)(); R.place(len(stops), flat, way, f(own), SEC(near), D(sec), D(lost), int(ok), int(linked), len(j) // 3, (D * max(1, len(j)))(*j), D(SPEED), D(LEG), out)
        if out[5]: got.append((own, f(own), *out[:5], ok, node[int(out[0])][2]))
        else: no.append((own, 'far' if out[6] else 'no_way'))
    pick = (ctypes.c_int * 64)(); k = R.cover(len(got), (ctypes.c_int * len(got))(*[g[1] for g in got]), (D * len(got))(*[g[6] for g in got]), short, pick)
    return short, [got[i] for i in pick[:k]], [g for i, g in enumerate(got) if i not in pick[:k]], no


name = lambda ids: f"{ids[0]}{'' if len(ids) == 1 else f' +{len(ids) - 1}'}"
if __name__ == '__main__':
    argv = ARGV
    for title, path in (('the shorter route (730 forces)', EV / 'i1903ea/guides/den-of-nalorakk.guide'), ('the present route (768 forces)', HERE / 'route-before.txt')):
        r = route(path); on = [i for ids, _ in r.values() for i in ids]; order = sorted(r)
        print(f'\n## {title}, +{LEVEL}: every pull dead: ' + ('nothing is short after any pull' if all(not plan(r, (), r[n][0][0], [m for m in order if m > n], SEC(n))[0] for n in order) else 'SHORT') + '\n')
        print('| missing | forces | short | fetched | its forces | before | way s | fight s | cost s | next cheapest that would do alone |\n|' + '---|' * 10)
        for n in order:
            ids = r[n][0]
            if '--creature' in argv: ids = [max(ids, key=lambda i: FC[SP[i][0]])]
            short, *rest = plan(r, ids, r[n][0][0], [m for m in order if m > n], SEC(n))
            lab = f'{n}' if '--creature' not in argv else f'{n}: one {SP[ids[0]][0]}'
            if not short: print(f'| {lab} | {f(ids)} | 0 | nothing | | | | | | |'); continue
            pick, other, no = rest; g = sorted((o for o in other if o[1] >= short), key=lambda o: o[6])[:2]
            if not pick: print(f'| {lab} | {f(ids)} | {short} | **none can be reached** ({len(other)} packs give {sum(o[1] for o in other)}) | | | | | | |'); continue
            print(f"| {lab} | {f(ids)} | {short} | {'; '.join(name(p[0]) for p in pick)} | {sum(p[1] for p in pick)} | {'; '.join(('into ' if p[3] else '') + str(p[8]) for p in pick)} | {sum(p[4] for p in pick):.0f} | {sum(p[5] for p in pick):.0f} | {sum(p[6] for p in pick):.0f} | {'; '.join(f'{name(o[0])} {o[1]} forces {o[6]:.0f} s' for o in g)} |")
