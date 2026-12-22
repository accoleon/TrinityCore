#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""rates.py ARCHIVE... - Arms casts per minute, share of the global cooldowns, damage and hits per cast and proc rates by the number of
targets (1, 2-3, 4-6, 7+: distinct creatures damaged in the 4 s around each second), for the five cached Arms players and ours.

Casts inside a Bladestorm are left out (the reference has none; the core of our archives let them through), and the filler rates are
also given per minute outside Bladestorm. The damage per second is as measured, those casts included."""
import statistics, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *

ORDER = ["Execute", "Execute free", "Cleave", "Overpower", "Mortal Strike", "Heroic Strike", "Slam", "Bladestorm", "Colossus Smash", "Avatar", "Sweeping Strikes"]
PROCS = ["Slayer's Strike", "Reap the Storm"]


def new():
    return {"s": Counter(), "free": Counter(), "n": defaultdict(Counter), "amt": defaultdict(Counter), "hits": defaultdict(Counter), "gap": defaultdict(list), "swing": defaultdict(list),
            "ev": defaultdict(Counter)}


def add(A, S):
    outside_bladestorm(S)
    tc = target_counts(S.dmg)
    for s, n in tc.items():
        if (i := band(n)) is not None:
            A["s"][i] += 1
            A["free"][i] += s not in S.busy
    prev = None
    for t, name, spell, x in S.casts:
        i = band(tc.get(int(t), 0))
        if i is None:
            continue
        A["n"][name][i] += 1
        if name == "Execute" and x["cost"] == 0:
            A["n"]["Execute free"][i] += 1
        if name in GCD:
            if prev and prev[1] != "Bladestorm" and 0.5 < t - prev[0] < 3:
                A["gap"][i].append(t - prev[0])
            prev = (t, name)
    last, lastmelee = {}, None
    for d in S.dmg:
        i = band(tc.get(int(d[0]), 0))
        if i is None:
            continue
        A["amt"][d[1]][i] += d[3]; A["hits"][d[1]][i] += 1; A["amt"]["all"][i] += d[3]
        if d[0] - last.get(d[1], -9) > .15:
            A["ev"][d[1]][i] += 1
        last[d[1]] = d[0]
        if d[1] == "melee":
            if lastmelee and d[0] - lastmelee < 4 and d[0] - lastmelee > 1:
                A["swing"][i].append(d[0] - lastmelee)
            lastmelee = d[0]


sides = []
main = new(); add(main, ref_side("26582959")); sides.append(("+24 ref", main))
others = new()
for r in list(REFS)[1:]:
    add(others, ref_side(r))
sides.append(("4 others", others))
for a in sys.argv[1:]:
    A = new(); n = 0
    for S in our_sides(a):
        add(A, S); n += 1
    sides.append((f"{Path(a.split(':')[0]).parent.name} ({n})", A))
L = [l for l, _ in sides]
for i, (lo, hi) in enumerate(BANDS):
    print(f"\n== {lo}-{hi} targets" if lo != hi else f"\n== {lo} target")
    print(f"{'':28s}" + "".join(f"{l:>14s}" for l in L))
    row = lambda n, f, p=1: print(f"{n:28s}" + "".join(f"{f(A):14,.{p}f}" for _, A in sides))
    mins = lambda A: max(A["s"][i], 1) / 60
    row("minutes", mins)
    row("minutes outside Bladestorm", lambda A: A["free"][i] / 60)
    row("damage per s, k", lambda A: A["amt"]["all"][i] / max(A["s"][i], 1) / 1000, 0)
    row("GCD casts / min", lambda A: sum(A["n"][n][i] for n in GCD) / mins(A))
    row("GCD between casts p25, s", lambda A: sorted(A["gap"][i])[len(A["gap"][i]) // 4] if A["gap"][i] else 0, 2)
    row("melee swing interval p50, s", lambda A: statistics.median(A["swing"][i]) if A["swing"][i] else 0, 2)
    print("-- casts per minute")
    for n in ORDER:
        row("  " + n, lambda A: A["n"][n][i] / mins(A))
    print("-- casts per minute outside Bladestorm")
    for n in ORDER:
        if n in GCD and n != "Bladestorm":
            row("  " + n, lambda A: A["n"][n][i] / max(1, A["free"][i]) * 60)
    print("-- share of the GCD casts, %")
    for n in ORDER:
        if n in GCD:
            row("  " + n, lambda A: 100 * A["n"][n][i] / max(1, sum(A["n"][m][i] for m in GCD)))
    print("-- damage k per cast | creatures hit per cast")
    for n, src in SOURCE.items():
        print(f"  {n:26s}" + "".join(f"{sum(A['amt'][s][i] for s in src) / max(A['n'][n][i], 1) / 1000:8.0f} |{sum(A['hits'][s][i] for s in src) / max(A['n'][n][i], 1):4.1f}" for _, A in sides))
    print("-- damage k per hit")
    for n in ("Execute", "Cleave", "Overpower", "Dreadnaught", "Mortal Strike", "Heroic Strike", "Slam", "Bladestorm", "Reap the Storm", "Slayer's Strike", "Colossus Smash", "Rend", "Deep Wounds", "Concussive Slam", "melee"):
        row("  " + n, lambda A: A["amt"][n][i] / max(1, A["hits"][n][i]) / 1000)
    print("-- procs per minute")
    for n in PROCS:
        row("  " + n, lambda A: A["ev"][n][i] / mins(A))
