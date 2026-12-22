#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""rage.py ARCHIVE... - Rage (tenths in the log, whole points here) of the five cached Arms players and ours: what one main-hand swing gives
(two casts with exactly one swing and no other gain between them), Rage at each cast by number of targets, income and spending per
minute, and the Rage lost at the 130 cap.

Income between two casts = Rage at the second - (Rage at the first - its cost); a swing between them that would pass 130 is counted
as lost for the part above it. Our rows carry no cost: 20 / 30 / 20 for Cleave / Mortal Strike / Slam and Heroic Strike; an Execute's
cost is not known, so intervals that begin with one are left out of our income."""
import statistics, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from arms_lib import *
CAP = 1300
COST = {"Cleave": 200, "Mortal Strike": 300, "Slam": 200, "Heroic Strike": 200, "Impending Victory": 100}


def add(A, S, ours):
    tc = target_counts(S.dmg)
    if ours:
        sw = [(t / 1000, d.get("outcome") == "crit", d) for t, _, d in S.P.db.rows([S.g], "damage", "white", 0, 10 ** 15, S.P.run) if d.get("outcome") in ("crit", "normal", "hit")]
    else:
        sw = [(d[0], d[5], None) for d in S.dmg if d[1] == "melee"]
    cs = [c for c in S.casts if (c[3]["rage"] or -1) >= 0]
    for a, b in zip(cs, cs[1:]):
        i = band(tc.get(int(a[0]), 0))
        if i is None:
            continue
        A["at"][i].append(a[3]["rage"])
        if b[0] - a[0] > 4:
            continue
        cost = a[3]["cost"] if not ours else COST.get(a[1], 0)
        if ours and a[1] == "Execute":
            continue
        n = [s for s in sw if a[0] < s[0] <= b[0]]
        gain = b[3]["rage"] - (a[3]["rage"] - cost)
        A["sec"][i] += b[0] - a[0]
        A["gain"][i] += max(gain, 0)
        A["swings"][i] += len(n)
        if len(n) == 1 and a[1] in ("Cleave", "Overpower") and b[3]["rage"] < CAP:
            A["one"][n[0][1]][gain] += 1
        if b[3]["rage"] >= CAP and n:
            want = sum(SWING[ours][s[1]] for s in n)
            A["lost"][i] += max(0, want - gain)


SWING = {False: {False: 0, True: 0}, True: {False: 0, True: 0}}
new = lambda: {"at": defaultdict(list), "one": defaultdict(Counter), "gain": Counter(), "lost": Counter(), "sec": Counter(), "swings": Counter()}
refs, ours = {r: ref_side(r) for r in REFS}, {a: our_sides(a) for a in sys.argv[1:]}
for pas in range(2):
    out = []
    for r, S in refs.items():
        A = new(); add(A, S, False); out.append((r[:8], A, False))
    for a, SS in ours.items():
        A = new()
        for S in SS:
            add(A, S, True)
        out.append((Path(a).parent.name, A, True))
    if pas == 0:
        for kind in (False, True):
            for crit in (False, True):
                c = Counter()
                for _, A, k in out:
                    if k == kind:
                        c += A["one"][crit]
                top = [(v, n) for v, n in c.most_common(12) if v > 100]
                SWING[kind][crit] = top[0][0] if top else 0
                print(f"Rage of one main-hand swing, {'ours' if kind else 'reference'} {'crit' if crit else 'hit '}: {', '.join(f'{v/10:.1f} x{n}' for v, n in top[:6])}")
print(f"\n{'':10s} {'targets':>8s} {'Rage at cast p10/p50/p90':>26s} {'at cap':>7s} {'income/min':>11s} {'lost/min':>9s} {'swings/min':>11s}")
for l, A, k in out:
    for i, (lo, hi) in enumerate(BANDS):
        x = sorted(A["at"][i])
        if len(x) < 20:
            continue
        m = A["sec"][i] / 60
        q = lambda f: x[int(len(x) * f)] / 10
        print(f"{l:10s} {f'{lo}-{hi}':>8s} {q(.1):10.0f} /{q(.5):5.0f} /{q(.9):5.0f}  {sum(v >= CAP for v in x) / len(x):7.2f} {A['gain'][i] / 10 / m:11.0f} {A['lost'][i] / 10 / m:9.0f} {A['swings'][i] / m:11.1f}")
