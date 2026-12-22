"""model.py: a recorded gather (common.ALL) through a build's BotGatherProjection.h: the creatures the party fought from their recorded contact, the decide row's party, rates and healing.
score(): projected first end against recorded first death: hit (both), miss (death, projected to live), false alarm (end, nobody died), quiet (neither)."""
import ctypes, sys
from pathlib import Path
from common import *
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE.parent / "i1903gf"))
import decisions as G, subprocess
D = ctypes.c_double; H = G.TREE / "src/server/game/Bots/BotGatherProjection.h"; OLDH = HERE / "before.h"   # before.h: ../i1903gf's rule
HP = {241808: 31.255e6, 241809: 6.523e6, 245855: 40.77e6, 241813: 27.28e6, 241814: 24.65e6, 241816: 24.5e6, 245752: 24.5e6}; TENDER = 241814
def lib(name, header, subs=(), flags=()):
    d = Path("/tmp/gp") / name; d.mkdir(exist_ok=True); h = Path(header).read_text()
    for a, b in subs: assert h.count(a) == 1, a; h = h.replace(a, b)
    (d / "BotGatherProjection.h").write_text(h); (d / "BotGatherCasts.h").write_text((G.TREE / "src/server/game/Bots/BotGatherCasts.h").read_text())
    (d / "Define.h").write_text("#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n")
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", *flags, f"-I{d}", str(HERE / "project.cpp"), "-o", f"/tmp/gp/{name}.so"], check=True)
    L = ctypes.CDLL(f"/tmp/gp/{name}.so"); P = ctypes.POINTER(D)
    L.project.argtypes = [ctypes.c_int, P, ctypes.c_int, P, D, D, D, ctypes.c_int, D, D, D, P, P, P]; L.caster.argtypes = [ctypes.c_int] + [D] * 6
    L.health.argtypes = [ctypes.c_int, D]; L.interrupt.argtypes = [D, D, ctypes.c_int]; L.stop.argtypes = [D, D, D] + [ctypes.c_int] * 3
    if "-DOLD" not in flags: L.learn.argtypes = [D] * 3; L.learn.restype = D
    return L
BEFORE = lambda: lib("before", OLDH, (), ("-DOLD",))
NOW = lambda: lib("now", H)
OLD = dict(spike={e: G.SPIKE.get(e, 0) for e in HP}, stack=G.STACK, drop={})       # the seeds of ../i1903gf
NEW = dict(spike=OLD["spike"], stack={e: .17 for e in HP}, drop={245855: 924e3, 241813: 488e3, 241814: 484e3, 241816: 518e3, 245752: 518e3, 241808: 210e3, 241809: 156e3})
FROM = {245855: 9.8}
def asym(v, r=4):
    """what LearnDrop settles at for the sample: the mean with every value above it counted r times"""
    x = st.mean(v)
    for _ in range(200): x = sum((r if y > x else 1) * y for y in v) / sum((r if y > x else 1) for y in v)
    return x
def case(f, seeds=False):
    d = f["d"]; k = mult(f["level"]) / mult(24); mx = collections.defaultdict(list)
    for t in f["taken"]:
        if t[8]: mx[t[1]].append(t[8])
    mem = [x.split(":") for x in d["members"].split()]; inc = {m[0]: float(m[2][:-1]) + .01 for m in mem if m[1] != "t"}; s = sum(inc.values())
    if not any(m[1] == "t" for m in mem) or not s: return None
    top = {m[0]: q(mx[m[0]], .5)[0] if mx[m[0]] else (1.4657e6 if m[1] == "t" else 1.05e6) for m in mem}
    tg = [(HP[l[2]] * k, l[2], l[0]) for l in f["life"].values() if l[2] in HP and (l[3] > .02 * HP[l[2]] * k or l[1] - l[0] >= 5)]
    if not tg: return None
    t0 = min(x[2] for x in tg); r = {}
    for e in HP:
        t, o = G.SEED[e]; t *= k; o *= k
        if e in f["rows"] and not seeds: t, o = f["rows"][e]
        r[e] = (t, 0.0 if e == TENDER else o)
    body = [(m[1] == "t", top[m[0]], top[m[0]], d["tank_reach"] if m[1] == "t" else d["other_reach"] * inc[m[0]] / s, d.get("tank_own", 1.0) if m[1] == "t" else d.get("other_own", 1.0)) for m in mem]
    return dict(tg=[(h, e, a - t0) for h, e, a in tg], body=body, rows=r, k=k, draw=max(d["proj_draw_s"], 1), d1=d["d1"], a=d["aoe_exp"], lust=bool(d["lust"]), burst=d.get("burst_ready", .67), heal=d["party_heal"])
def setup(L, k):
    L.clear(); [L.health(e, h * k) for e, h in HP.items()]; L.caster(TENDER, 1.5, 3.6, 2.5, 549e3 * k / 5, 549e3 * k / 5, 0); L.caster(TENDER, 9.5, 31, 3.5, 0, 0, .2)
    [L.interrupt(*x) for x in G.KICKS]; [L.stop(*x) for x in G.STOPS]
def run(L, c, P, heal=None):
    """(kill s or None, first end s or None, who: 0 the tank, lowest pool share); P: spike and drop at +24 {entry}, stack {entry}"""
    setup(L, c["k"]); t = []
    for h, e, a in c["tg"]:
        tk, ot = c["rows"][e]; sp = P["spike"].get(e, 0) * c["k"]; t += [h, e, tk, ot, sp if sp > 0 else 10 * ot, a, FROM.get(e, 0), 0, P["stack"].get(e, .17), P["drop"].get(e, 0) * c["k"]]
    b = [x for z in c["body"] for x in z]; r = [D(), D(), D()]
    i = L.project(len(c["tg"]), (D * len(t))(*t), len(c["body"]), (D * len(b))(*b), c["draw"], c["d1"], c["a"], int(c["lust"]), 1.0, c["burst"], heal or c["heal"], *r)
    return (r[0].value if r[0].value >= 0 else None), (r[1].value if r[1].value >= 0 else None), i, r[2].value
def size(n): return "1-3" if n < 4 else "4-7" if n < 8 else "8-11" if n < 12 else "12+"
def score(C, res, groups=("all",)):
    """{group: [hit, miss, false alarm, quiet, deaths missed]}"""
    T = collections.defaultdict(lambda: [0, 0, 0, 0, 0])
    for (f, c), r in zip(C, res):
        end = r[0] is None or r[1] is not None; dead = bool(f["deaths"]); j = 0 if end and dead else 1 if dead else 2 if end else 3
        for g in ("all", f"+{f['level']}", f"+{f['level']} {size(len(c['tg']))}"): T[g][j] += 1; T[g][4] += (not end) * len({n for _, n in f["deaths"]})
    return T
def show(name, T, only=None):
    print(name)
    for g in sorted(T, key=lambda g: (g != "all", g[:3], len(g), {"1-3": 0, "4-7": 1, "8-11": 2, "12+": 3}.get(g[4:], -1))):
        if only and g not in only: continue
        h, m, a, n, dm = T[g]; print(f"   {g:9s} deaths foreseen {h:3d} missed {m:3d} | nobody died: refused {a:3d} let through {n:3d} | let through {m + n:3d}, a death in {100 * m / max(1, m + n):.0f}%, members lost in them {dm}")
CASES = [(f, c) for f in ALL() if f["level"] >= 20 and (c := case(f))]
