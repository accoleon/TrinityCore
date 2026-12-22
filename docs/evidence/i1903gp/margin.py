"""margin.py: how near the +24 reference's first gather is to its end under the rule: every measured drop of that log scaled until a member ends, by UNHEALED_SEC (DROP_RISE 4)."""
from grid import *
import grid as GR
for u in (2.0, 2.5, 3.0, 3.25, 3.5):
    LL = lib(f"m{u}", H, [(U0, f"UNHEALED_SEC = {u}")]); base = dict(GR.REFD); best = 0
    for s in range(50, 160):
        GR.REFD = {e: d * s / 100 for e, d in base.items()}
        if ref(LL, NEW) == "lives": best = s
    GR.REFD = base; print(f"UNHEALED_SEC {u}: the reference lives with its drops up to x{best / 100:.2f}")
