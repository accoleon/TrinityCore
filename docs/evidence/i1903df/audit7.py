#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""audit7.py ARGS... - mplus-compare audit with the per-ability tables cut to the 1-s bins with 7+ targets.

Loads tools/mplus-compare/mplus-compare as a module and wraps its summarize() so ability_rows() keeps only the bins
where the player damaged >= AOE_MIN (env, default 7) distinct targets. Same arguments as `mplus-compare audit`.
"""
import importlib.machinery, importlib.util, os, sys
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader)
mpc = importlib.util.module_from_spec(spec)
sys.modules["mpc"] = mpc
loader.exec_module(mpc)
AOE = int(os.environ.get("AOE_MIN", "7"))
orig = mpc.summarize
_in_rows = [False]
orig_rows = mpc.ability_rows

def summ(players, aoe_min=None):
    return orig(players, aoe_min if aoe_min else (AOE if _in_rows[0] else None))

def rows(*a, **k):
    _in_rows[0] = True
    try:
        return orig_rows(*a, **k)
    finally:
        _in_rows[0] = False

mpc.summarize = summ
mpc.ability_rows = rows
sys.argv = ["mplus-compare", "audit"] + sys.argv[1:]
mpc.main()
