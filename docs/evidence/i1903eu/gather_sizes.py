"""gather_sizes.py: the packs the capacity rule takes of route pulls 1-8 and 10-12 for a median +24 party (i1903dt/sequence.py's party: 0.80M
on one creature, exponent 0.61, tank reach 0.35, others 1.1), before (strikes on the lowest creature, no cooldown term) and after (strikes
on the largest, `BurstPlan` with 0-3 of the damage dealers' major cooldowns ready). Projected draw + kill seconds."""
import collections, json, os, pickle, sqlite3, statistics, sys, tempfile, types
from pathlib import Path
DT = Path(__file__).resolve().parent.parent / "i1903dt"
sys.path.insert(0, str(DT)); os.chdir(DT)
stub = types.ModuleType("load"); stub.load = lambda *a: {}; stub.json, stub.sqlite3, stub.collections, stub.st, stub.pickle = json, sqlite3, collections, statistics, pickle
sys.modules["load"] = stub
FOCUS, BURST, HEAL = "low", None, False


def burst(t):
    """BotGatherCapacity's BurstPlan::At with three damage dealers that know a major cooldown; BURST = the share ready."""
    if BURST is None:
        return 1.0
    return (1 + (BURST if t % (20 / .34) < 20 else 0) + (0 if t < 20 else (1 - BURST) * .34)) / 1.34


def source(name, subs):
    text = (DT / f"{name}.py").read_text()
    for a, b in subs:
        assert a in text, (name, a); text = text.replace(a, b)
    m = types.ModuleType(name); m.__file__ = str(DT / f"{name}.py"); m.cfg = sys.modules[__name__] if __name__ != "__main__" else sys.modules["__main__"]
    sys.modules[name] = m; exec(compile(text, name, "exec"), m.__dict__); return m


source("model", [("low=min(al,key=lambda i:hs[i]);", "low=(min if cfg.FOCUS=='low' else max)(al,key=lambda i:hs[i]);"), ("t<ls else 1)", "t<ls else 1)*cfg.burst(t)")])
source("proj", [("low=min(al,key=lambda i:hs[i]);", "low=(min if cfg.FOCUS=='low' else max)(al,key=lambda i:hs[i]);"), ("(t-D)/m<40 else 1)", "(t-D)/m<40 else 1)*cfg.burst((t-D)/m)"),
    ("if pool[n]<=OPT['spk']*SPK[e]+SPS*rest:", "if pool[n]<=max(0,OPT['spk']*SPK[e]+SPS*(rest if not cfg.HEAL else rest*(1-selfo)-(cap*need[n]/tot if tot else 0))):")])
sys.modules["proj"].cfg = sys.modules["model"].cfg
import proj; proj.cfg = sys.modules["__main__"]
with tempfile.TemporaryDirectory() as d:
    for n in ("dd", "df", "dn", "de"):
        pickle.dump([], open(f"{d}/f_{n}.pkl", "wb"))
    os.chdir(d); import replay; os.chdir(DT)
import sequence
for cap in (153e3, 204e3):
    for tag, foc, bur, HEAL in ((*x, h) for h in (False, True) for x in (("before", "low", None), ("largest, mean cooldowns", "high", None), ("largest, 0 of 3 ready", "high", 0.0), ("largest, 2 of 3 ready", "high", 2 / 3), ("largest, 3 of 3 ready", "high", 1.0))):
        FOCUS, BURST = foc, bur
        for part, pulls, spirit in (("1-8", list(range(1, 9)), 45), ("10-12", [10, 11, 12], None)):
            out, tot = sequence.run(pulls, spirit, cap, "new")
            print(f"healing {cap / 1e3:.0f}k  {tag:24s} spike less healing {str(HEAL):5s} {part:6s} {tot:4d} s  " + "  ".join(f"{p} ({n}, {k} s)" for p, n, k in out))
