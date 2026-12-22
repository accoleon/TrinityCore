#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""rates_by_targets.py ARGS... - casts per minute of Arms and Outlaw by the number of distinct targets the player damages in a
4-s window around each second (1-2, 3-6, 7+), reference against ours, on mplus-compare's run window; then the median and
10th-percentile interval between two casts of the same spell. Same arguments as `mplus-compare census`."""
import importlib.machinery, importlib.util, os, statistics, sys
from collections import Counter, defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", loader)); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
BANDS = ((1, 2), (3, 6), (7, 99))


def bins(dmg):
    b = defaultdict(set)
    for t, tgt in dmg:
        b[int(t)].add(tgt)
    return {s: len(set().union(*(b.get(s + k, set()) for k in range(-2, 2)))) for s in range(min(b), max(b) + 1)} if b else {}


def band(n):
    return next((i for i, (lo, hi) in enumerate(BANDS) if lo <= n <= hi), None)


def add(acc, casts, dmg):
    tb = bins(dmg)
    for s, n in tb.items():
        if band(n) is not None:
            acc["secs"][band(n)] += 1
    last = {}
    for t, name in casts:
        i = band(tb.get(int(t), 0))
        if i is not None:
            acc["n"][name][i] += 1
        if name in last and t - last[name] < 30:
            acc["gap"][name].append(t - last[name])
        last[name] = t


def new():
    return {"secs": Counter(), "n": defaultdict(Counter), "gap": defaultdict(list)}


def census(ctx):
    rw = ctx.win.ref(ctx.ref, ctx.parties)
    rc = mpc.ref_player_casts(ctx.ref, rw.lo, rw.hi, dedupe_ms=250)
    rd = mpc.ref_player_damage(ctx.ref, rw.lo, rw.hi)
    for spec in ("Rogue-Outlaw", "Warrior-Arms"):
        a = ctx.ref_spec(spec)[0]
        R, O = new(), new()
        add(R, [(c[0], str(ctx.spells.name(c[1])).lower()) for c in rc[a] if c[1] != 426586], [(d[0], d[5]) for d in rd[a]])
        for P, w in mpc.window_parties(ctx):
            for g, m in P.members.items():
                if m["spec"] == spec:
                    cs = mpc.dedupe_casts(mpc.our_casts(P, g, w.lo, w.hi, mpc.ALL_SOURCES))
                    add(O, [(c[0] / 1000, str(ctx.spells.name(c[1])).lower()) for c in cs],
                        [(d[0] / 1000, d[4]) for d in mpc.our_damage(P, g, w.lo, w.hi)])
        print(f"\n== {spec}: seconds with 1-2 / 3-6 / 7+ targets: reference {[R['secs'][i] for i in range(3)]}, ours {[O['secs'][i] for i in range(3)]}")
        print(f"   {'casts per minute':26s} " + " ".join(f"{lo:>4d}-{hi:<3d} ref  ours" for lo, hi in BANDS) + "   interval p10/p50 ref | ours")
        for s in sorted(set(R["n"]) | set(O["n"]), key=lambda s: -sum(O["n"][s].values())):
            v = []
            for i in range(3):
                v += [R["n"][s][i] / R["secs"][i] * 60 if R["secs"][i] else 0, O["n"][s][i] / O["secs"][i] * 60 if O["secs"][i] else 0]
            if max(v) < .5:
                continue
            q = lambda xs: f"{sorted(xs)[len(xs)//10]:.1f}/{statistics.median(xs):.1f}" if xs else "-"
            print(f"   {s[:26]:26s} " + " ".join(f"{v[2*i]:12.1f} {v[2*i+1]:5.1f}" for i in range(3)) + f"   {q(R['gap'][s])} | {q(O['gap'][s])}")
    sys.exit(0)


mpc.census = census; mpc.ANALYSES["census"] = census
sys.argv = ["mplus-compare", "census"] + sys.argv[1:]
mpc.main()
