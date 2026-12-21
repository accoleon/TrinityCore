#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""cover7.py --ref R --ours DB[:RUN] - Feral in the 1-s bins with 7+ targets: mean targets damaged per bin, and per bin
the distinct targets ticked by Rip 1079 / Rake 155722 / Dreadful Wound 441812 / Tear 391356 within the bin and the bin
before it (the tick period is 0.8-1.9 s), as a share of the targets damaged."""
import importlib.machinery, importlib.util, os, sys
from collections import defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
DOTS = (1079, 155722, 441812, 391356)
SPEC = os.environ.get("SPEC", "Druid-Feral")

def cover(players, label):
    nb, ntg, dot = 0, 0, defaultdict(int)
    for p in players:
        bins, ticks = defaultdict(set), defaultdict(lambda: defaultdict(set))
        for d in p["damage"]:
            b = int(d[0]); bins[b].add(d[5])
            if d[1] in DOTS:
                ticks[d[1]][b].add(d[5])
        for b, s in list(bins.items()):
            if len(s) < 7:
                continue
            nb += 1; ntg += len(s)
            for sp in DOTS:
                dot[sp] += len((ticks[sp].get(b, set()) | ticks[sp].get(b - 1, set())) & (bins[b] | bins.get(b - 1, set())))
    print(f"{label}: 7+ bins {nb}, targets per bin {ntg / nb if nb else 0:.2f}; "
          + ", ".join(f"{sp} {dot[sp] / nb if nb else 0:.2f} ({dot[sp] / ntg if ntg else 0:.2f})" for sp in DOTS))

import argparse
ap = argparse.ArgumentParser()
ap.add_argument("--ref", default="26582959"); ap.add_argument("--ours", action="append", default=[]); ap.add_argument("--party")
a = ap.parse_args()
kw = dict(cache=None, ref_sel=a.ref, level=None, ours_specs=a.ours, party=a.party, window="run", before=3.0, after=29.0,
          pulls=None, ref_end=None, ref_begin=None, ref_stand=None, gather_min=8)
ctx = mpc.build_ctx(kw, "audit")
rw = ctx.win.ref(ctx.ref, ctx.parties)
rdmg = mpc.ref_player_damage(ctx.ref, rw.lo, rw.hi)
cover([{"damage": rdmg.get(x, [])} for x in ctx.ref_spec(SPEC)], "reference")
ours = []
for P, w in mpc.window_parties(ctx):
    for g, m in P.members.items():
        if m["spec"] == SPEC:
            ours.append({"damage": [((t - w.lo) / 1000, s_, am, pet, False, tg) for t, s_, am, pet, tg, te in mpc.our_damage(P, g, w.lo, w.hi)]})
cover(ours, f"ours ({len(ours)} players)")
