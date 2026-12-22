#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""ref_seq.py SPEC FROM TO - the reference player's cast sequence (mplus-compare's cached Casts/Friendlies) with the
distinct targets it damages in the cast's second: `t spell targets`."""
import importlib.machinery, importlib.util, os, sys
from collections import defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", loader)); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
SPEC, LO, HI = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
def census(ctx):
    a = ctx.ref_spec(SPEC)[0]
    bins = defaultdict(set)
    for d in mpc.ref_player_damage(ctx.ref, LO, HI)[a]:
        bins[int(d[0])].add(d[5])
    prev = None
    for t, s, tgt, e in mpc.ref_player_casts(ctx.ref, LO, HI)[a]:
        print(f"{t:7.2f} {'+%.2f' % (t - prev) if prev else '':>6s} {s:>8} {ctx.spells.name(s):24s} targets {len(bins[int(t)])}")
        prev = t
    sys.exit(0)
mpc.census = census; mpc.ANALYSES["census"] = census
sys.argv = ["mplus-compare", "census", "--ref", "26582959"]
mpc.main()
