"""clock.py: i1903ex's simulation of the seconds to the death of route pull 12 (read from slice/i1903ex) with its Python projection replaced by the server's: the merged rules
with the members' real maximum health, and this branch's; with and without i1903ex's overlap. Members' pools are asked as shares of their own maximum."""
import subprocess, sys, types, random, statistics as st
from projlib import *
HERE_DT = HERE.parent / "i1903dt"
src = subprocess.run(["git", "show", "slice/i1903ex:docs/evidence/i1903ex/overlap_sim.py"], cwd=HERE, capture_output=True, text=True, check=True).stdout
import os, tempfile, pickle, json, sqlite3, collections
sys.path.insert(0, str(HERE_DT)); os.chdir(HERE_DT)
stub = types.ModuleType("load"); stub.load = lambda *a: {}; stub.json, stub.sqlite3, stub.collections, stub.st, stub.pickle = json, sqlite3, collections, st, pickle
sys.modules["load"] = stub
X = types.ModuleType("overlap_sim"); X.__file__ = str(HERE_DT.parent / "i1903ex" / "overlap_sim.py"); exec(compile(src.split("if __name__ == '__main__':")[0], "overlap_sim", "exec"), X.__dict__)
MAX = [1.465e6, 1.089e6, 1.05e6, 1.01e6, 1.146e6]; VER = "new"
def proj(cr, m, pools, draw):
    sh = [p / X.HPM for p in pools]; old = VER == "old"; corr = 1 if old else 1.15
    b = [(i == 0, MAX[i] * sh[i], MAX[i], m["rt"] * corr if i == 0 else m["ro"] / 4, (.65 if i == 0 else .46) if old else 1.0) for i in range(5)]
    d = draw / X.MARGIN; last = max([c[2] for c in cr if c[2] < 40] or [0])
    k, s, i, l = project(VER, [(h, e, a) for e, h, a in cr if h > 0], b, max(d, 0), m["d1"], m["a"], False, 1.0, .5, m["heal"])
    return None if k is not None and s is None else (s or 0, "t" if i == 0 else "d")
X.project = proj
rnd = random.Random(1903)
dec = dict(d1=[722, 731, 792, 818, 830, 844, 860, 875, 911], a=[.54, .57, .60, .60, .61, .62, .64, .65, .68], rt=[.28, .28, .29, .30, .33, .35, .37, .39, .43], ro=[.98, 1.0, 1.02, 1.06, 1.14, 1.19, 1.24, 1.32, 1.39],
           cap=[189, 201, 210, 227, 241, 251, 260, 274, 289], draw=[9, 9.7, 10.4, 11, 11.9, 12.5, 13, 13, 14.4])
M = []
for _ in range(100):
    m = {k: rnd.choice(v) for k, v in dec.items()}; m["d1"] *= 1e3; m["cap"] *= 1e3; M.append(m)
for name, ver, heals, ov in (("merged rules, real maximum health", "old", (153, 180, 204), 0), ("the same with i1903ex's overlap", "old", (153, 180, 204), 1), ("this branch", "new", (204, 245, 290), 0), ("this branch with i1903ex's overlap", "new", (204, 245, 290), 1)):
    VER = ver; R = []; sizes = []
    for i, m in enumerate(M):
        m["heal"] = heals[i % 3] * 1e3; R.append(X.play(m, "new", ov, 1, ahead=2))
    q = lambda i, p: sorted(r[i] for r in R)[int(p * (len(R) - 1))]
    print(f"{name:38s} route pull 12 dead: median {q(0, .5):.0f} s (10th {q(0, .1):.0f}, 90th {q(0, .9):.0f}); nobody fights {q(1, .5):.0f}, one or two creatures {q(2, .5):.0f}")
