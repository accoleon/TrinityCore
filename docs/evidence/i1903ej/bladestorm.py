#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""bladestorm.py ARCHIVE... - Bladestorm in the five cached Arms fights and ours: strikes, length, filler casts inside it and how many of
them dealt no damage, triggered procs landing inside it, and the state it is cast in (seconds since Colossus Smash and Avatar,
Sudden Death up, Cleave ready, the three Imminent Demise stacks = ten strikes). At 3 or more targets for the state."""
import sys
from collections import Counter
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *
PROC = {1306639: "Venomfang Burst", 1310209: "Void Eruption", 1310088: "Acidbrood Scourge", 1286970: "Rune of Unleashed Fire", 445579: "Slayer's Strike"}


def med(v):
    return sorted(v)[len(v) // 2] if v else float("nan")


def go(label, sides, ref):
    n, C, span, strikes, cs, inside, dead, proc = 0, Counter(), [], [], [], Counter(), Counter(), Counter()
    before = Counter()
    for S in sides:
        tc = target_counts(S.dmg)
        casts = [c for c in S.casts if c[1] in GCD]
        for i, (t, name, spell, x) in enumerate(casts):
            if name != "Bladestorm":
                continue
            ts = []
            for d in S.dmg:
                if d[1] == "Bladestorm" and t - .4 <= d[0] <= t + 7.5 and (not ts or d[0] - ts[-1] > .04):
                    ts.append(d[0])
            if len(ts) < 5:
                continue
            n += 1; strikes.append(len(ts)); span.append(ts[-1] - ts[0])
            lo, hi = ts[0] + .1, ts[-1] - .1
            for u, m, _, _ in casts:
                if lo < u < hi and m != "Bladestorm":
                    inside[m] += 1
                    dead[m] += not any(d[1] == m and u - .15 < d[0] < u + .6 for d in S.dmg)
            for d in S.dmg:
                if lo < d[0] < hi and d[2] in PROC:
                    proc[PROC[d[2]]] += 1
            if tc.get(int(t), 0) >= 3:
                C["n"] += 1
                p = [c[0] for c in casts[:i] if c[1] == "Colossus Smash"]
                if p:
                    cs.append(t - p[-1])
                    C["Colossus Smash in the last 10 s"] += t - p[-1] <= 10
                a = [c[0] for c in S.casts if c[1] == "Avatar" and c[0] <= t + .1]
                C["Avatar in the last 20 s"] += bool(a and t - a[-1] <= 20)
                q = [c[0] for c in casts[:i] if c[1] == "Cleave"]
                C["Cleave ready"] += not q or t - q[-1] > 3.3
                if i:
                    before[casts[i - 1][1]] += 1
                if ref:
                    b = next((d[6].get("buffs") or "" for d in reversed([d for d in S.dmg if t - 1.5 < d[0] <= t + .02])), "")
                    C["Sudden Death up"] += "52437" in b.split(".")
    print(f"\n== {label}: {n} Bladestorms, strikes p50 {med(strikes)}, first to last strike p50 {med(span):.2f} s, ten strikes or more {sum(s >= 10 for s in strikes) / n:.2f}")
    print("   filler casts inside (of them without damage): " + (", ".join(f"{k} {v} ({dead[k]})" for k, v in inside.most_common()) or "none"))
    print("   proc hits per Bladestorm: " + ", ".join(f"{k} {proc[k] / n:.2f}" for k in PROC.values()))
    print(f"   cast on 3+ targets {C['n']}: " + ", ".join(f"{k} {C[k] / C['n']:.2f}" for k in ("Colossus Smash in the last 10 s", "Avatar in the last 20 s", "Cleave ready") + (("Sudden Death up",) if ref else ())))
    print(f"   seconds since Colossus Smash p50 {med(cs):.1f}; cast before it: {before.most_common(6)}")


go("5 references", [ref_side(r) for r in REFS], True)
for a in sys.argv[1:]:
    go(Path(a).parent.name, our_sides(a), False)
