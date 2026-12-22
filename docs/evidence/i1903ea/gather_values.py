"""gather_values.py: the 939 recorded gathers (../i1903fi/replay.py) and the projected clock (../i1903fi/clock.py, i1903ex's simulation) with the merged
BotGatherProjection.h, for the server's values and for one stricter value at a time. Run ../i1903fi/build.sh and ../i1903fi/extract.py first.

The overlap asks the merged ProjectBeside: the creatures the party fights are in reach from the start, the brought ones stand after the draw. The boss pull is
route pull 12's second plus a second leg drawn from i1903ff's range (triangular 153, 210, 338 s). The clock has no death, wipe or cooldown use: a lower bound.
r: a member other than the tank must hold r times its spike line; seed: the healing capacity's seed; cap: the most creatures a gather may hold."""
import collections, os, random, statistics as st, subprocess, sys, types
from pathlib import Path
FI = Path(__file__).resolve().parent.parent / "i1903fi"; sys.path[:0] = [str(FI.parent / "i1903eu"), str(FI)]
import ctypes, replay, projlib as P
RS = (1.03, 1.05, 1.07, 1.1, 1.15, 1.2)
line = "if (body.Pool > line || body.Survival"
h = (P.HERE.parents[2] / "src/server/game/Bots/BotGatherProjection.h").read_text(); assert h.count(line) == 1
for r in RS:
    d = Path(f"/tmp/fi/s{r}"); d.mkdir(exist_ok=True); (d / "BotGatherProjection.h").write_text(h.replace(line, f"if (body.Pool > line * (body.Tank ? 1.0 : {r}) || body.Survival"))
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", f"-I{d}", "-I/tmp/fi/inc", str(FI / "project.cpp"), "-o", f"/tmp/fi/s{r}.so"], check=True)
    P.LIB[f"s{r}"] = ctypes.CDLL(f"/tmp/fi/s{r}.so"); P.LIB[f"s{r}"].project.argtypes = P.LIB["new"].project.argtypes

src = subprocess.run(["git", "show", "slice/i1903ex:docs/evidence/i1903ex/overlap_sim.py"], cwd=FI, capture_output=True, text=True, check=True).stdout.split("if __name__ == '__main__':")[0]
for a, b in (("[[c[0], c[1], 0] for c in fighting]", "[[c[0], c[1], 0, 1] for c in fighting]"), ("[list(c[:2]) + [0] for c in fighting]", "[list(c[:2]) + [0, 1] for c in fighting]"),
             ("[[c[0], HP[c[0]], m['draw']] for u in group", "[[c[0], HP[c[0]], 0] for u in group")):
    assert src.count(a) == 1, a; src = src.replace(a, b)
DT = FI.parent / "i1903dt"; sys.path.insert(0, str(DT)); os.chdir(DT); import json, pickle, sqlite3
stub = types.ModuleType("load"); stub.load = lambda *a: {}; stub.json, stub.sqlite3, stub.collections, stub.st, stub.pickle = json, sqlite3, collections, st, pickle; sys.modules["load"] = stub
X = types.ModuleType("overlap_sim"); X.__file__ = str(DT.parent / "i1903ex" / "overlap_sim.py"); exec(compile(src, "overlap_sim", "exec"), X.__dict__)
MAX = [1.465e6, 1.089e6, 1.05e6, 1.01e6, 1.146e6]; VER, CAP = "new", 99


def proj(cr, m, pools, draw):
    if sum(c[1] > 0 for c in cr) > CAP: return 0, "c"
    b = [(i == 0, MAX[i] * p / X.HPM, MAX[i], m["rt"] * 1.15 if i == 0 else m["ro"] / 4, 1.0) for i, p in enumerate(pools)]
    k, s, i, _ = P.project(VER, [(c[1], c[0], c[2], len(c) > 3) for c in cr if c[1] > 0], b, draw / X.MARGIN if draw else m["draw"], m["d1"], m["a"], False, 1.0, .5, m["heal"])
    return None if k is not None and s is None else (s or 0, "t" if i == 0 else "d")


X.project = proj
rnd = random.Random(1903)
dec = dict(d1=[722, 731, 792, 818, 830, 844, 860, 875, 911], a=[.54, .57, .60, .60, .61, .62, .64, .65, .68], rt=[.28, .28, .29, .30, .33, .35, .37, .39, .43], ro=[.98, 1.0, 1.02, 1.06, 1.14, 1.19, 1.24, 1.32, 1.39],
           cap=[189, 201, 210, 227, 241, 251, 260, 274, 289], draw=[9, 9.7, 10.4, 11, 11.9, 12.5, 13, 13, 14.4])
M = []
for _ in range(100):
    m = {k: rnd.choice(v) for k, v in dec.items()}; m["d1"] *= 1e3; m["cap"] *= 1e3; M.append(m)
LEG = [rnd.triangular(153, 338, 210) for _ in range(2000)]
q = lambda v, p: sorted(v)[int(p * (len(v) - 1))]


def row(name, ver="new", seed=245, cap=99):
    global VER, CAP
    VER, CAP = ver, cap; C = collections.Counter(); T = collections.Counter()
    for f, (tg, body, draw, d1, a, lust) in replay.CASES:
        r = P.project(ver, tg, body(ver), draw, d1, a, lust, 1.0, .67, seed * 1e3); ok = r[0] is not None and r[1] is None and len(tg) <= cap
        for g in ("all", "8+" if len(tg) >= 8 else "-"): C[g, replay.cls(f)] += ok; T[g, replay.cls(f)] += 1
    R = {}
    for ov in (1, 0):
        R[ov] = []; big = []
        for i, m in enumerate(M):
            m["heal"] = (204, 245, 290)[i % 3] * 1e3 * seed / 245; R[ov].append(X.play(m, "new", ov, 1, ahead=2)[0])
    boss = [a + b for a in R[1] for b in LEG]
    print(f"{name:22s}" + "".join(f"| {g} clean {C[g, 'clean']}/{T[g, 'clean']}, 1-2 deaths {C[g, '1-2 deaths']}/{T[g, '1-2 deaths']}, lost {C[g, 'lost']}/{T[g, 'lost']} " for g in ("all", "8+"))
          + f"| pull 12 dead {q(R[1], .5):.0f} ({q(R[1], .1):.0f}-{q(R[1], .9):.0f}), without overlap {q(R[0], .5):.0f} ({q(R[0], .1):.0f}-{q(R[0], .9):.0f}) | boss {q(boss, .5):.0f} ({q(boss, .1):.0f}-{q(boss, .9):.0f})", flush=True)


row("the server's values")
for r in RS: row(f"spike line x {r}", ver=f"s{r}")
for s in (225, 204, 180, 153, 130): row(f"healing seed {s}k", seed=s)
for c in (17, 14, 12, 10, 8, 7, 6): row(f"at most {c} creatures", cap=c)
