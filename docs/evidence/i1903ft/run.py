"""usage: uv run --with numpy python run.py kills.json [N]: before and after at the boss health curves of the five kills of +21 or more, three seeds of N (default 1000) a row"""
import sys
import numpy as np
import replay as R
from steps import BASE, LOW, curves, row
if __name__ == "__main__":
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 1000; print("first = who dies first; up to each bellow = first deaths")
    for kill, dur, ours, last, b in curves(sys.argv[1]):
        P = R.fight_plan(ours, dur); F = {k: P[k] for k in ("Barkskin", "Survival Instincts")}; new = dict(bear=1, release=.5, near=.25)
        print(f"== {kill['run']} +{kill['level']}, {dur:.0f} s; plan " + "; ".join(f"{k} " + " ".join(str(i) for _, i in v) for k, v in P.items()))
        go = lambda name, need=LOW, **own: row(name, "ours", ours, dur, n, raid=last, need=need, own=own, **BASE)
        go("before"); go("the Feral's plan", plan=F, **new); go("every member's plan (this branch)", plan=P, **new)
        if kill["run"] != 26582959: continue
        go("this branch, with i1903fo's Cat Form row", plan=P, cat=.5, **new)
        go("this branch, Frenzied Regeneration at 70% after a bellow", plan=P, regen=.7, **new)
        go("this branch, the instant heals not counted", need=R.CLEAN, plan=P, **new)
        go("this branch, the reference's healing", need=R.REF, plan=P, **new)
        row("this branch, no Toxic Spores and no Bonespikes", "ours", ours, dur, n, raid=last, need=LOW, own=dict(plan=P, **new), one=True, **BASE)
