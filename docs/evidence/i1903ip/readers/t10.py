"""t10.py WORKDIR PARTY MEMBER LO HI: one member's target, order and walk rows."""
import sys
from common import *
W, k, m, lo, hi = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4]), float(sys.argv[5]); P = cached(sys.argv[6] if len(sys.argv) > 6 else W + "/ih8.pkl", None)[k]
for s, mm, kk, d in P["other"]:
    if mm == m and lo <= s < hi and not kk.startswith(("facing", "rotation.cast_v", "damage", "metrics", "spacing.posture", "heal")): print(f"{s:6.1f} {kk} " + " ".join(f"{a}={b}" for a, b in d.items() if b not in ("", None, 0, False))[:300])
