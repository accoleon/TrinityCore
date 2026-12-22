"""usage: uv run --with numpy python causes.py kills.json [N]: for each member that dies first in a replay, the hit that killed it by the event it belongs to, at 26582959's curve"""
import collections, sys
import numpy as np
import replay as R
from steps import BASE, LOW, curves
def table(kw, ours, dur, n):
    out = {m: collections.Counter() for m in R.M}
    for s in (1, 2, 3):
        dead, cause, low, used = R.replay("ours", ours, dur, n, seed=s, **kw); f = dead.min(1)
        for r in np.where(np.isfinite(f))[0]:
            t = f[r]; ev = max((x for x in ours if x[1] in ("bellow", "supplies") and x[0] + (3 if x[1] == "bellow" else 0) <= t + .05), key=lambda x: x[0], default=(0, "?"))
            i = sum(a == ev[1] and x <= ev[0] for x, a in ours); lag = t - ev[0] - (3 if ev[1] == "bellow" else 0)
            out[R.M[int(dead[r].argmin())]][f"{ev[1]} {i}" + (" hit" if ev[1] == "bellow" and lag < .15 else " ticks" if ev[1] == "bellow" and lag < 10.5 else "" if ev[1] == "supplies" and lag < 7 else " later")] += 1000 / (3 * n)
    return out
if __name__ == "__main__":
    kill, dur, ours, last, b = next(curves(sys.argv[1])); n = int(sys.argv[2]) if len(sys.argv) > 2 else 1000
    for m, c in table(dict(raid=last, need=LOW, **BASE), ours, dur, n).items(): print(f"{m:7} {sum(c.values()):4.0f}: " + ", ".join(f"{k} {v:.0f}" for k, v in c.most_common(9)))
