"""rule.py: every recorded gather of party run 1 and 2 through BotGatherProjection.h before (f023ca7f1b7) and now, with the creatures the party fought from their recorded contact, this branch's drops and the
decide row's party; the curve as each build learns it from the same party's earlier gathers (learn.py). Foreseen: a projected end (or no kill) in a gather with a death; false: one in a gather nobody died in."""
import sys, subprocess, ctypes
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path.insert(1, str(HERE.parent / "i1903gp"))
import model as M, learn as LS
from model import *
HERE = Path(__file__).resolve().parent; TREE = HERE.parents[2]; TMP = Path("/tmp/gw/lib"); TMP.mkdir(exist_ok=True, parents=True); SPIRIT, EFFIGY, EFFIGY_HP = 245855, 245567, 3.53e6
def lib(name, header, flags=()):
    d = TMP / name; d.mkdir(exist_ok=True); (d / "BotGatherProjection.h").write_text(header); (d / "BotGatherCasts.h").write_text((TREE / "src/server/game/Bots/BotGatherCasts.h").read_text())
    (d / "Define.h").write_text("#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n")
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", *flags, f"-I{d}", str(HERE / "project.cpp"), "-o", str(TMP / f"{name}.so")], check=True); L = ctypes.CDLL(str(TMP / f"{name}.so")); P = ctypes.POINTER(D)
    L.project.argtypes = [ctypes.c_int, P, ctypes.c_int, P, D, D, D, ctypes.c_int, D, D, D, P, P, P]; L.caster.argtypes = [ctypes.c_int] + [D] * 6; L.health.argtypes = [ctypes.c_int, D]; L.exposure.restype = D
    L.interrupt.argtypes = [D, D, ctypes.c_int]; L.stop.argtypes = [D, D, D] + [ctypes.c_int] * 3; L.learn.argtypes = [D] * 3; L.learn.restype = D
    L.now = "BEFORE" not in "".join(flags)
    if L.now: L.summon.argtypes = [ctypes.c_int, ctypes.c_int, D, D, D]
    return L
BASE = "f023ca7f1b7"; H = "src/server/game/Bots/BotGatherProjection.h"
OLDL = lib("before", subprocess.run(["git", "-C", str(TREE), "show", f"{BASE}:{H}"], capture_output=True, text=True, check=True).stdout, ("-DBEFORE",)); NOWL = lib("now", (TREE / H).read_text())
GAIN = {True: .5, False: 1.0}; SEEDS = (2.0, .45)
def prepare(L, k):
    setup(L, k)
    if L.now: L.summon(SPIRIT, EFFIGY, 5.5, 25.5, EFFIGY_HP * k)
def curves():
    """{(set, run, group, seq): (M, a)}: the curve this build holds at each decision"""
    LS.MA.clear(); LS.run(True, .5, *SEEDS); K = {id(f): f for f in LS.F}; return {(*K[i]["key"], K[i]["d"]["seq"]): v for i, v in LS.MA.items()}
def ask(L, c, curve=None, summons=True):
    prepare(L, c["k"]) if summons else setup(L, c["k"]); t = []
    for h, e, a in c["tg"]:
        tk, ot = c["rows"][e]; sp = NEW["spike"].get(e, 0) * c["k"]; t += [h, e, tk, ot, sp if sp > 0 else 10 * ot, a, FROM.get(e, 0), 0, .17, NEW["drop"].get(e, 0) * c["k"]]
    b = [x for z in c["body"] for x in z]; r = [D(), D(), D()]; d1, a = (c["d1"], c["a"]) if not curve else (c["seed"] * curve[0], curve[1])
    i = L.project(len(c["tg"]), (D * len(t))(*t), len(c["body"]), (D * len(b))(*b), c["draw"], d1, a, int(c["lust"]), GAIN[bool(curve)], c["burst"], c["heal"], *r)
    return (r[0].value if r[0].value >= 0 else None), (r[1].value if r[1].value >= 0 else None), i, r[2].value
if __name__ == "__main__":
    CU = curves(); X = []
    for f in LS.F:
        if f["o"]["outcome"] == "overlapped" or f["level"] < 20: continue
        c = case(dict(f, rows={e: v[:2] for e, v in f["rows"].items()}))
        if c: c["seed"] = f["seed"]; c["cu"] = CU.get((*f["key"], f["d"]["seq"]), SEEDS if f["d"]["seq"] == 1 else (f["d"]["damage_mult"], f["d"]["aoe_exp"])); X.append((f, c))
    print(len(X), "gathers; by half of the parties: foreseen of the gathers with a death, false of those without")
    V = {"before": lambda c: ask(OLDL, c), "struck until dead only": lambda c: ask(NOWL, c, None, False), "+ the curve": lambda c: ask(NOWL, c, c["cu"], False), "now (+ what the Spirit summons)": lambda c: ask(NOWL, c, c["cu"])}
    for nm, v in V.items():
        R = [v(c) for f, c in X]; print(nm)
        for g, sel in (("+24", lambda f: f["level"] == 24), ("+24, 8 and more chosen", lambda f: f["level"] == 24 and f["d"]["chosen"] >= 8), ("+20", lambda f: f["level"] == 20)):
            o = []
            for h in (0, 1):
                Y = [(f, r) for (f, c), r in zip(X, R) if f["half"] == h and sel(f)]; end = lambda r: r[0] is None or r[1] is not None; de = sum(bool(f["deaths"]) for f, r in Y)
                o.append(f"{sum(bool(f['deaths']) and end(r) for f, r in Y)} of {de}, {sum(not f['deaths'] and end(r) for f, r in Y)} of {len(Y) - de}")
            print(f"   {g:24s}", " | ".join(o))
        k = sorted(r[0] / f["o"]["fight_s"] for (f, c), r in zip(X, R) if f["o"]["outcome"] == "kill" and not f["deaths"] and r[0]); print("   projected kill over the recorded fight, nobody died, 10/50/90 %:", " ".join(f"{k[int(len(k) * z)]:.2f}" for z in (.1, .5, .9)))
