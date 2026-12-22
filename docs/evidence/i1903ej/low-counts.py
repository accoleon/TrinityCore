#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""low-counts.py ARCHIVE... - casts per minute outside Bladestorm at exactly 1, 2, 3, 4 and 5 targets: the five references pooled and ours."""
import sys
from collections import Counter
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *
A = ["Cleave", "Execute", "Overpower", "Mortal Strike", "Heroic Strike", "Slam", "Colossus Smash"]
print(f"{'':14s}{'targets':>8s}{'minutes':>9s}" + "".join(f"{a:>16s}" for a in A))
for label, sides in [("5 references", [ref_side(r) for r in REFS])] + [(Path(a).parent.name, our_sides(a)) for a in sys.argv[1:]]:
    s, n = Counter(), Counter()
    for S in sides:
        outside_bladestorm(S); tc = target_counts(S.dmg)
        for sec, k in tc.items():
            s[k] += sec not in S.busy
        for c in S.casts:
            n[tc.get(int(c[0]), 0), c[1]] += 1
    for k in range(1, 6):
        print(f"{label:14s}{k:8d}{s[k] / 60:9.1f}" + "".join(f"{n[k, a] / s[k] * 60:16.1f}" for a in A))
