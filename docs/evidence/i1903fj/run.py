"""usage: uv run --with numpy python run.py kills.json [N]: the reference and our party before and after, three seeds a row, at the boss health curve of
26582959 and, held out, of the other kills of +21 or more"""
import json, sys
import numpy as np
import replay as R
# ours with the instant heals on an endangered member, from the cast rates of healer_casts.py (README.md): not measured
LOW = [R.OURS[0][:4] + [200, 270], R.OURS[1][:4] + [200, 270]]
BASE = dict(bear="first", floor=.25, reflect=2)
def row(name, side, casts, dur, n, **kw):
    d = [R.replay(side, casts, dur, n, seed=s, **kw)[0] for s in (1, 2, 3)]; a = np.concatenate(d); f = a.min(1); lost = np.isfinite(f); h = [t + 3 for t, x in casts if x == "bellow"]
    print(f"  {name:66} lost {1000 * lost.mean():4.0f} (seeds {', '.join(f'{1000 * np.isfinite(x.min(1)).mean():.0f}' for x in d)}), first death median {np.median(f[lost]) if lost.any() else 0:.0f} s; lost by member "
          + " ".join(f"{m} {1000 * np.isfinite(a[:, i]).mean():.0f}" for i, m in enumerate(R.M)) + "; first deaths up to each bellow and after the last " + " ".join(f"{1000 * ((f >= x) & (f < y)).mean():.0f}" for x, y in zip([0] + h, h + [999])))
if __name__ == "__main__":
    kills = json.load(open(sys.argv[1])); n = int(sys.argv[2]) if len(sys.argv) > 2 else 1000
    for kill in sorted((k for k in kills if k["level"] >= 21), key=lambda k: k["run"] != 26582959):
        first, cross = R.curve(kill); dur = kill["dur"] - first; ours = R.script("new", [c - first for c in cross], dur); b = sum(a == "bellow" and t + 10 <= dur for t, a in ours); last = ((b - 4, b - 1), (b - 3,), (b - 2,))
        print(f"== our schedule at the health curve of {kill['run']} +{kill['level']}, {dur:.0f} s, {b} bellows")
        if kill["run"] == 26582959:
            own = [(t, a) for t, a, _ in R.logged(kill)]
            row("the model check: the kill's own damage, casts and healing", "ref", own, kill["dur"], n, logs=kill); row("the kill's casts and healing, the targets drawn", "ref", own, kill["dur"], n, soak="ref", cure="settled")
        row("before (the rules of i1903fc)", "ours", ours, dur, n, **BASE)
        row("the tank on every mushroom near it", "ours", ours, dur, n, soak="tank", **BASE)
        row("the raid cooldowns on the last four bellows", "ours", ours, dur, n, raid=last, **BASE)
        row("the instant heals on an endangered member (estimated)", "ours", ours, dur, n, need=LOW, **BASE)
        row("all three (this branch)", "ours", ours, dur, n, soak="tank", raid=last, need=LOW, **BASE)
        if kill["run"] == 26582959:
            row("all three, the most stacks cured first", "ours", ours, dur, n, soak="tank", cure="stacks", raid=last, need=LOW, **BASE)
            row("all three, the tank cured last", "ours", ours, dur, n, soak="tank", cure="tank_last", raid=last, need=LOW, **BASE)
            row("all three, cures wait for the wave's last mushroom", "ours", ours, dur, n, soak="tank", cure="settled", raid=last, need=LOW, **BASE)
            row("all three with the reference's healing", "ours", ours, dur, n, soak="tank", raid=last, need=R.REF, **BASE)
