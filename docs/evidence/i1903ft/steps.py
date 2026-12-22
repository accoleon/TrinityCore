"""usage: uv run --with numpy python steps.py kills.json [N]: i1903fj's result with each correction of the model, at the boss health curve of 26582959"""
import json, sys
import numpy as np
import replay as R
OLD = [R.OURS[0][:4] + [200, 270], R.OURS[1][:4] + [200, 270]]; LOW = [R.CLEAN[0][:4] + [190, 260], R.CLEAN[1][:4] + [190, 260]]
BASE = dict(bear="first", floor=.25, reflect=2, soak="tank")
def row(name, side, casts, dur, n, **kw):
    d = [R.replay(side, casts, dur, n, seed=s, **kw)[0] for s in (1, 2, 3)]; a = np.concatenate(d); f = a.min(1); lost = np.isfinite(f); h = [t + 3 for t, x in casts if x == "bellow"]
    print(f"  {name:60} lost {1000 * lost.mean():4.0f} ({', '.join(f'{1000 * np.isfinite(x.min(1)).mean():.0f}' for x in d)}); " + " ".join(f"{m} {1000 * np.isfinite(a[:, i]).mean():.0f}" for i, m in enumerate(R.M))
          + "; first " + " ".join(f"{1000 * ((f == a[:, i]) & lost).mean():.0f}" for i in range(4)) + "; up to each bellow, after the last " + " ".join(f"{1000 * ((f >= x) & (f < y)).mean():.0f}" for x, y in zip([0] + h, h + [999])), flush=True)
def curves(path):
    for kill in sorted((k for k in json.load(open(path)) if k["level"] >= 21), key=lambda k: k["run"] != 26582959):
        first, cross = R.curve(kill); dur = kill["dur"] - first; ours = R.script("new", [c - first for c in cross], dur); b = sum(a == "bellow" and t + 10 <= dur for t, a in ours)
        yield kill, dur, ours, ((b - 4, b - 1), (b - 3,), (b - 2,)), b
if __name__ == "__main__":
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 1000
    kill, dur, ours, last, b = next(curves(sys.argv[1])); own = [(t, a) for t, a, _ in R.logged(kill)]
    print("first = who dies first; up to each bellow = first deaths")
    for fix in (False, True):
        row(f"model check: the kill's damage and casts, fix {fix}", "ref", own, kill["dur"], n, logs=kill, fix=fix)
        row(f"the kill's casts, targets drawn, fix {fix}", "ref", own, kill["dur"], n, soak="ref", cure="settled", fix=fix)
    row("ours, i1903fj", "ours", ours, dur, n, raid=last, need=OLD, fix=False, **BASE)
    row("ours, the members' talents", "ours", ours, dur, n, raid=last, need=OLD, **BASE)
    row("ours, and the healing without 458724", "ours", ours, dur, n, raid=last, need=LOW, **BASE)
