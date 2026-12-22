#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""gcd.py ARCHIVE... - the time between two filler casts beyond the global cooldown at the warrior's own haste (1.5 s x melee swing / 3.6 s,
the median swing of the 15 s around), 3 or more targets, Bladestorm left out: the delay of a cast that follows at once (gaps up to
1.8 x the global cooldown) and the share of the filler time spent in longer gaps."""
import statistics, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *


def go(label, sides):
    late, idle, total = [], 0, 0
    for S in sides:
        outside_bladestorm(S)
        tc = target_counts(S.dmg)
        if hasattr(S, "P"):
            sw = sorted(t / 1000 for t, _, d in S.P.db.rows([S.g], "damage", "white", 0, 10 ** 15, S.P.run) if d.get("hand") == "main")
        else:
            sw = [d[0] for d in S.dmg if d[1] == "melee"]
        cs = [c for c in S.casts if c[1] in GCD]
        for a, b in zip(cs, cs[1:]):
            g = b[0] - a[0]
            if a[1] == "Bladestorm" or b[1] == "Bladestorm" or g > 5 or tc.get(int(a[0]), 0) < 3:
                continue
            v = [y - x for x, y in zip(sw, sw[1:]) if a[0] - 15 < y < a[0] + 15 and 1 < y - x < 3.7]
            if len(v) < 4:
                continue
            gcd = max(.75, 1.5 * statistics.median(v) / 3.6)
            total += g
            if g < 1.8 * gcd:
                late.append(g - gcd)
            else:
                idle += g - gcd
    late.sort()
    print(f"{label:10s} n {len(late):6d}  delay after the global cooldown p25/p50/p75 {late[len(late)//4]*1000:5.0f} /{late[len(late)//2]*1000:5.0f} /{late[3*len(late)//4]*1000:5.0f} ms   longer gaps {idle/total:.2f} of the time")


for r, l in REFS.items():
    go(f"{l} {r[:6]}", [ref_side(r)])
for a in sys.argv[1:]:
    go(Path(a).parent.name, our_sides(a))
