#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""procs.py ARCHIVE... - the procs behind Execute and Overpower, the five cached Arms players against ours.

A Slayer's Strike belongs to the last global-cooldown ability (retail lands it about 0.6 s after the cast, ours at once), Reap the
Storm to the last one too (retail 0.4 s after a Cleave, 0.8 s after a free Execute). `free` is the log's Execute without a Rage
cost, a spent Sudden Death; ours has no cost in its rows, so ours is an Execute with a Reap the Storm (Imminent Demise: 100%).
Casts inside a Bladestorm are left out.
The rule's Sudden Death grants: 1.7 a minute x haste, one per three Slayer's Strikes, one per Colossus Smash (Tactical Edge)."""
import bisect, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *
AB = ("Cleave", "Execute", "Overpower", "Mortal Strike", "Heroic Strike", "Slam", "Colossus Smash", "Bladestorm")
RAGE = ("Cleave", "Mortal Strike", "Heroic Strike", "Slam", "Execute")
K = ((1, 1), (2, 2), (3, 3), (4, 5), (6, 7), (8, 10), (11, 99))


def groups(S, name, gap):
    out = []
    for d in S.dmg:
        if d[1] == name and (not out or d[0] - out[-1] > gap):
            out.append(d[0])
    return out


def new():
    A = defaultdict(Counter); A["x"] = Counter(); return A


def add(A, S, ref):
    outside_bladestorm(S)
    cs = [c for c in S.casts if c[1] in GCD]
    ts = [c[0] for c in cs]
    ss, rs = Counter(), Counter()
    for name, C, gap, reach in (("Slayer's Strike", ss, .02, 1.0), ("Reap the Storm", rs, .25, 1.0)):
        for t in groups(S, name, gap):
            k = bisect.bisect_right(ts, t + (0 if ref else .12)) - 1
            if name == "Slayer's Strike":
                A["x"]["ss"] += 1
            if k >= 0 and t - ts[k] < reach:
                C[k] += 1
    cl = defaultdict(set)
    for d in S.dmg:
        if d[1] == "Cleave":
            k = bisect.bisect_right(ts, d[0] + .12) - 1
            if k >= 0 and d[0] - ts[k] < .5:
                cl[k].add(d[4])
    A["x"]["s"] += len({int(d[0]) for d in S.dmg})
    for k, (t, n, sp, x) in enumerate(cs):
        A["n"][n] += 1; A["ss"][n] += ss[k] > 0
        if n == "Execute":
            f = x["cost"] == 0 if ref else rs[k] > 0
            A["x"]["free"] += f; A["x"]["freereap"] += bool(f and rs[k])
        if n == "Cleave":
            i = next((i for i, (lo, hi) in enumerate(K) if lo <= len(cl[k]) <= hi), None)
            if i is not None:
                A["cn"][i] += 1; A["cs"][i] += ss[k] > 0; A["cr"][i] += rs[k] > 0
    A["x"]["rage"] += sum(c[1] in RAGE for c in cs)


sides = []
tot = new()
for r in REFS:
    A = new(); S = ref_side(r); add(A, S, True); add(tot, S, True); sides.append((r[:8], A))
sides.append(("5 refs", tot))
for a in sys.argv[1:]:
    A = new()
    for S in our_sides(a):
        add(A, S, False)
    sides.append((Path(a).parent.name, A))
print(f"{'':40s}" + "".join(f"{l:>10s}" for l, _ in sides))
row = lambda n, f, p=2: print(f"{n:40s}" + "".join(f"{f(A):10.{p}f}" for _, A in sides))
per = lambda v, A: v / A["x"]["s"] * 60
row("minutes with damage", lambda A: A["x"]["s"] / 60, 0)
print("Slayer's Strike per cast")
for n in AB:
    row("  " + n, lambda A: A["ss"][n] / max(1, A["n"][n]))
print("Cleave by creatures hit: casts, Slayer's Strike, Reap the Storm")
for i, (lo, hi) in enumerate(K):
    row(f"  {lo}-{hi} casts", lambda A: A["cn"][i], 0)
    row(f"  {lo}-{hi} Slayer's Strike", lambda A: A["cs"][i] / max(1, A["cn"][i]))
    row(f"  {lo}-{hi} Reap the Storm", lambda A: A["cr"][i] / max(1, A["cn"][i]))
print("Sudden Death")
row("  Slayer's Strikes / min", lambda A: per(A["x"]["ss"], A))
row("  Colossus Smash / min", lambda A: per(A["n"]["Colossus Smash"], A))
row("  granted by the rule / min", lambda A: 1.7 * 1.4 + per(A["x"]["ss"] / 3 + A["n"]["Colossus Smash"], A))
row("  free Executes / min", lambda A: per(A["x"]["free"], A))
row("  free Executes with Reap the Storm", lambda A: A["x"]["freereap"] / max(1, A["x"]["free"]))
print("Overpower")
row("  Rage abilities cast / min", lambda A: per(A["x"]["rage"], A))
row("  granted: 12 s recharge x1.4 + 30% / min", lambda A: 7.0 + .3 * per(A["x"]["rage"], A))
row("  casts / min", lambda A: per(A["n"]["Overpower"], A))
