"""lib.py: the recorded gathers (extract.py) and a build's BotGatherProjection.h over them. F: one dict a closed decision."""
import collections, ctypes, pickle, statistics as st, subprocess
from pathlib import Path
HERE = Path(__file__).resolve().parent; TREE = HERE.parents[3]; TMP = Path("/home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/scratch"); D = ctypes.c_double
SETS = ("p4", "p5", "hs", "hr3", "hn", "hl", "hc", "hu", "hx", "ib", "ie", "ia", "ii"); H = "src/server/game/Bots/BotGatherProjection.h"; BASE = "84c188b7f52"
SPIRIT, STRIKER, GATHERER, TENDER, MATRIARCH, YEARLING, EFFIGY = 245855, 241816, 241813, 241814, 241808, 241809, 245567
mult = lambda k: 1.07 ** max(min(k, 10) - 1, 0) * 1.1 ** max(k - 10, 0)
SEED = {}  # entry: tank, other, spike, spike_from, drop at +24
for l in """241808 165629 0 0 0 210000|241809 37504 0 0 0 156000|241813 87965 17949 418000 0 488000|241814 49563 0 313000 0 484000|241816 78086 104253 1071000 0 518000|241869 199463 74598 745000 0 -1|241872 95172 0 0 0 0
241874 72013 1395 96000 0 217000|241876 99283 60603 635000 0 611000|241911 100943 154286 530000 0 480000|245139 28319 0 242000 0 -1|245146 178794 180103 1012000 0 -1|245752 78086 104253 999000 0 518000|245855 163490 153689 1268000 9.8 924000
250478 104463 341486 808000 0 422000""".replace("\n", "|").split("|"): e, *v = l.split(); SEED[int(e)] = [float(x) for x in v]
HP = {241808: 31.255e6, 241809: 6.523e6, 245855: 40.77e6, 241813: 27.28e6, 241814: 24.65e6, 241816: 24.5e6, 245752: 24.5e6, 241869: 54.3e6}
def build(name, header, flags=()):
    d = TMP / "lib" / name; d.mkdir(exist_ok=True, parents=True); (d / "BotGatherProjection.h").write_text(header); (d / "BotGatherCasts.h").write_text((TREE / "src/server/game/Bots/BotGatherCasts.h").read_text())
    (d / "Define.h").write_text("#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n"); so = str(TMP / "lib" / f"{name}.so")
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", *flags, f"-I{d}", str(HERE / "project.cpp"), "-o", so], check=True); L = ctypes.CDLL(so); P = ctypes.POINTER(D); I = ctypes.c_int
    L.summon.argtypes = [I, I, D, D, D]; L.caster.argtypes = [I] + [D] * 7; L.interrupt.argtypes = [D, D, I]; L.stop.argtypes = [D, D, D, I, I, I]; L.ask.argtypes = [I, P, I, P, P, P, P, P]; L.curve.argtypes = [I, P, I, P, P, I, P]
    if "-DTRACE" in flags: L.trace.argtypes = L.curve.argtypes; L.chance.argtypes = [I, P, I, P, P, D]; L.chance.restype = D
    if "-DMOMENTS" in flags: L.moments.argtypes = L.curve.argtypes
    return L
HOOKED = (("namespace BotGatherProjection\n{", "#include <functional>\nstatic std::function<void(double, std::size_t, double, double)> Hook;\nnamespace BotGatherProjection\n{"), ("body.Deaths += now;", "body.Deaths += now; if (Hook) Hook(t, i, body.Pool, loss[i]);"))
BEFORE = lambda: build("before", subprocess.run(["git", "-C", str(TREE), "show", f"{BASE}:{H}"], capture_output=True, text=True, check=True).stdout, ("-DBEFORE",))
def NOW():
    h = (TREE / H).read_text()
    for a, b in HOOKED: assert h.count(a) == 1, a; h = h.replace(a, b)
    return build("now", h, ("-DTRACE",))
def BURSTS():
    """this build's header with every member's loss a second and the second and third moments its creatures' bursts add to it (`Target::Spike` over SPIKE_SEC, as often as gives the creature's mean)"""
    h = subprocess.run(["git", "-C", str(TREE), "show", f"{BASE}:{H}"], capture_output=True, text=True, check=True).stdout
    for a, b in (("namespace BotGatherProjection\n{", "#include <functional>\nstatic std::function<void(double, std::size_t, double, double)> Hook;\nstatic std::function<void(double, std::size_t, double, double)> Hook2;\nnamespace BotGatherProjection\n{"),
        ("body.Deaths += now;", """body.Deaths += now; if (Hook) Hook(t, i, body.Pool, loss[i]);
                if (Hook2) { double v = 0, k = 0, reach = 0; for (Body const& b : bodies) if (!b.Tank) reach += b.Reach; if (!body.Tank) for (Target const& g : creatures) if (g.Health > 0.0 && g.ArriveSec <= t) { double const m = g.Other * body.Reach, r = g.Spike / SPIKE_SEC * reach; if (r > m) { v += m * (r - m); k += m * (r - m) * (r - 2 * m); } } Hook2(t, i, v, k); }""")): assert h.count(a) == 1, a; h = h.replace(a, b)
    return build("bursts", h, ("-DTRACE", "-DMOMENTS"))
def moments(L, f, seconds=300, **kw):
    """[second][member] (pool, loss a second, the bursts' variance, their third moment), names, maximum health"""
    setup(L, mult(f["level"]) / mult(24)); t, b, a, names = case(f, **kw); m = len(names); o = (D * (4 * seconds * m))(); n = L.moments(len(t) // 9, arr(t), m, arr(b), arr(a), seconds, o)
    return [[tuple(o[4 * (s * m + i) + j] for j in range(4)) for i in range(m)] for s in range(n)], names, [b[5 * i + 2] for i in range(m)]
def arr(v): return (D * len(v))(*v)
def setup(L, k):
    L.clear(); L.caster(TENDER, 24.65e6 * k, 1.5, 3.6, 2.5, 110e3 * k, 110e3 * k, 0); L.caster(TENDER, 24.65e6 * k, 9.5, 31, 3.5, 0, 0, .2); L.summon(SPIRIT, EFFIGY, 5.5, 25.5, 3.53e6 * k)
    for x in [(15, 0, 0)] * 4 + [(12, 0, 1)]: L.interrupt(*x)
    for x in [(60, 0, 3, 1, 1, 1), (45, 0, 4, 0, 0, 1), (30, 0, 4, 0, 1, 0), (30, 0, 4.6, 0, 1, 0)]: L.stop(*x)
F = [dict(f, set=k) for k in SETS for f in pickle.load(open(TMP / f"g_{k}.pkl", "rb"))]
_hp = collections.defaultdict(list)
for f in F:
    for s0, s1, e, dmg, dead in f["life"].values():
        if dead and s0 > .5: _hp[e].append(dmg / mult(f["level"]) * mult(24))
for e, v in _hp.items():
    if e not in HP and e in SEED and len(v) >= 5: HP[e] = st.median(v)
def rows(f, seeds=False):
    """the rows in force at the decision: tank, other, spike, spike_from, drop"""
    k = mult(f["level"]) / mult(24); r = {}
    for e, v in SEED.items():
        t, o, sp, fr, dr = v; r[e] = [t * k, o * k, (sp or 10 * o) * k, fr, (dr if dr >= 0 else .8 * (sp or 10 * o)) * k]
        if e in f["rows"] and not seeds: x = f["rows"][e]; r[e] = [x[0], x[1], x[2] or 10 * x[1], fr, x[3] if x[3] is not None and x[3] >= 0 else .8 * (x[2] or 10 * x[1])]
    return r
def pools(f):
    """each member's maximum health before its first loss, else its median: {name: max}"""
    out = {}
    for n, r in f["role"].items():
        v = [(s, m) for s, x, h, m in f["hp"] if x == n] + [(t[0], t[8]) for t in f["taken"] if t[1] == n and t[8]]; v.sort(); pre = [m for s, m in v if s <= 0]
        out[n] = pre[-1] if pre else v[0][1] if v else (1.4657e6 if r == "t" else 1.03e6)
    return out
def met(f):
    """the creatures the party met: (health, entry, first contact); one dead before the gather's first second is none of them"""
    k = mult(f["level"]) / mult(24); return sorted(((HP[l[2]] * k, l[2], max(0.0, l[0])) for l in f["life"].values() if l[2] in HP and (l[3] > .02 * HP[l[2]] * k or l[1] - l[0] >= 5) and l[0] <= f["o"]["fight_s"] and l[1] >= 0), key=lambda x: x[2])
def stood(f):
    """the recorded stand: the outcome's draw_s, else the first second in which the party dealt a tenth of its peak"""
    return f["o"]["draw_s"] if (f["o"].get("draw_s") or -1) >= 0 else None
def case(f, R=None, targets=None, draw=None):
    d = f["d"]; R = R or rows(f); P = pools(f); mem = [x.split(":") for x in d["members"].split()]; inc = {m[0]: float(m[2][:-1]) + .01 for m in mem if m[1] != "t"}; s = sum(inc.values()) or 1; g = targets or met(f)
    t = [y for h, e, a in g for y in (h, e, R[e][0], R[e][1], R[e][2], a, R[e][3], R[e][4], 0)]
    b = [y for m in mem for y in (m[1] == "t", P[m[0]], P[m[0]], d["tank_reach"] if m[1] == "t" else d["other_reach"] * inc[m[0]] / s, d["tank_own"] if m[1] == "t" else d["other_own"])]
    n = sum(any(m[0].startswith(x) for x in ("Tuf", "Tre", "Sae")) for m in mem); return t, b, [draw if draw is not None else max(1.0, d["proj_draw_s"]), d["d1"], d["aoe_exp"], int(d["lust"]), .5 * n / 3, d["burst_ready"], d["party_heal"]], [m[0] for m in mem]
def ask(L, f, **kw):
    """(kill s or None, first end s or None, its member's role, the damage at the stand)"""
    setup(L, mult(f["level"]) / mult(24)); t, b, a, names = case(f, **kw)
    if not t: return None
    k, st0 = D(), D(); sv = (D * len(names))(); i = L.ask(len(t) // 9, arr(t), len(names), arr(b), arr(a), k, st0, sv)
    return (k.value if k.value >= 0 else None), (0.0 if i == -2 else sv[i] if i >= 0 else None), f["role"][names[i]] if i >= 0 else None, st0.value
def curve(L, f, seconds=200, **kw):
    setup(L, mult(f["level"]) / mult(24)); t, b, a, names = case(f, **kw); o = (D * seconds)(); L.curve(len(t) // 9, arr(t), len(names), arr(b), arr(a), seconds, o); return list(o)
def trace(L, f, seconds=300, **kw):
    """[second][member] (pool, loss a second), the members' names, their maximum health"""
    setup(L, mult(f["level"]) / mult(24)); t, b, a, names = case(f, **kw); m = len(names); o = (D * (2 * seconds * m))(); n = L.trace(len(t) // 9, arr(t), m, arr(b), arr(a), seconds, o)
    return [[(o[2 * (s * m + i)], o[2 * (s * m + i) + 1]) for i in range(m)] for s in range(n)], names, [b[5 * i + 2] for i in range(m)]
def chance(L, f, limit=.25, **kw): setup(L, mult(f["level"]) / mult(24)); t, b, a, names = case(f, **kw); return L.chance(len(t) // 9, arr(t), len(names), arr(b), arr(a), limit)
def died(f): return next((s for s, _ in f["deaths"] if s >= 0), None)
def q(v, *ps): v = sorted(v); return [v[min(len(v) - 1, int(p * len(v)))] for p in ps] if v else [float("nan")] * len(ps)
def size(n): return "1-3" if n < 4 else "4-7" if n < 8 else "8-11" if n < 12 else "12+"
