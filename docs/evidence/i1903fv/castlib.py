"""The projection with casts (cast.cpp) in ../i1903fi's replays: P.LIB["cast"] the server's rule, P.LIB["health"] the same with the strikes still on the creature with the most
health, P.LIB["new"] the merged rule before this branch. `setup(key, ...)` sets the creatures' casts, the party's answer and the health and damage of a key level.
Earth Bolt 549k on one random member, Healing Breeze a fifth of the maximum health (../i1903fn/README.md, SpellEffect), timers from smart_scripts of 241814."""
import ctypes, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; FI = HERE.parent / "i1903fi"; sys.path[:0] = [str(HERE.parent / "i1903eu"), str(FI)]
import projlib as P
TREE = HERE.parents[2]; BOTS = TREE / "src/server/game/Bots"; TENDER = 241814; D = ctypes.c_double
BASEHP, BASEROWS = dict(P.HP), {e: list(r) for e, r in P.ROWS.items()}
for name, old, new in (("cast", "", ""), ("health", "bool const castersFirst = casts.Overrun();", "bool const castersFirst = false;")):
    d = Path(f"/tmp/fv/{name}"); d.mkdir(parents=True, exist_ok=True); h = (BOTS / "BotGatherProjection.h").read_text(); assert not old or h.count(old) == 1
    (d / "BotGatherProjection.h").write_text(h.replace(old, new) if old else h); (d / "BotGatherCasts.h").write_text((BOTS / "BotGatherCasts.h").read_text())
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", f"-I{d}", "-I/tmp/fi/inc", str(HERE / "cast.cpp"), "-o", f"/tmp/fv/{name}.so"], check=True)
    L = P.LIB[name] = ctypes.CDLL(f"/tmp/fv/{name}.so"); L.project.argtypes = P.LIB["new"].project.argtypes
    L.caster.argtypes = [ctypes.c_int] + [D] * 6; L.health.argtypes = [ctypes.c_int, D]; L.interrupt.argtypes = [D, D, ctypes.c_int]; L.stop.argtypes = [D, D, D] + [ctypes.c_int] * 3; L.counts.argtypes = [ctypes.POINTER(D)]
CAST = ("cast", "health")
# our party: Pummel, Kick, Skull Bash, Spear Hand Strike; Wind Shear. Leg Sweep, Paralysis (the tank's, from the stand on), Storm Bolt, Kidney Shot, Blind
KICKS = [(15, 0, 0)] * 4 + [(12, 0, 1)]
STOPS = [(60, 0, 3, 1, 1, 1), (45, 0, 4, 0, 0, 1), (30, 0, 4, 0, 1, 0), (30, 0, 4.6, 0, 1, 0), (120, 0, 5, 0, 0, 0)]


def setup(key=24, kicks=KICKS, stops=STOPS, bolt=549e3, members=5, casts=True):
    k = 1.1 ** (key - 24)
    for e in BASEHP: P.HP[e] = BASEHP[e] * k
    for e in BASEROWS: P.ROWS[e] = [x * k for x in BASEROWS[e]]
    for v in CAST:
        L = P.LIB[v]; L.clear()
        for e, h in P.HP.items(): L.health(e, h)
        if casts:
            L.caster(TENDER, 1.5, 3.6, 2.5, bolt * k / members, bolt * k / members, 0); L.caster(TENDER, 9.5, 31, 3.5, 0, 0, .2)
        for x in kicks: L.interrupt(*x)
        for x in stops: L.stop(*x)


_project = P.project
def project(ver, *a):
    row = P.ROWS[TENDER]; keep = row[1]
    if ver in CAST: row[1] = 0.0            # the seed row's damage on the others is Earth Bolt's: the casts count it
    try: return _project(ver, *a)
    finally: row[1] = keep
P.project = project


def counts(ver):
    c = (D * 6)(); P.LIB[ver].counts(c); return dict(zip(("begun", "kicked", "stopped", "finished", "healed", "kill"), c))
