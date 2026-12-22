#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""strike-value.py - the reference players' own hits (all creatures hit within 0.3 s of the cast) of a hard-cast Mortal Strike, an Execute that costs
Rage and an Execute on Sudden Death, per target count. Unhinged's Mortal Strikes (inside Bladestorm) are not casts here. The five players
pooled: mean damage per cast in k, creatures hit, Rage paid."""
import sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *
R = defaultdict(list)
for sel in REFS:
    S = outside_bladestorm(ref_side(sel))
    tc = target_counts(S.dmg)
    for t, name, _, x in S.casts:
        if name not in ("Mortal Strike", "Execute", "Overpower"):
            continue
        key = name if name != "Execute" else ("Execute, Sudden Death" if x["cost"] == 0 else "Execute, Rage")
        hits = [d for d in S.dmg if d[1] == name and t - .05 <= d[0] <= t + .3]
        n = tc.get(int(t), 0)
        R[key, "3-6" if 3 <= n <= 6 else "7+" if n >= 7 else "1-2"].append((sum(d[3] for d in hits), len(hits), x["cost"] or 0))
for (k, b), v in sorted(R.items(), key=lambda i: (i[0][1], i[0][0])):
    n = len(v)
    print(f"{b:4s} targets  {k:22s} n {n:4d}  damage per cast {sum(a for a, _, _ in v) / n / 1000:6.0f} k  creatures {sum(h for _, h, _ in v) / n:.2f}  Rage {sum(c for _, _, c in v) / n / 10:.0f}")
