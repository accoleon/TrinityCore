"""project.py: damage a second per dealer at 0-10 and 10-40 s of a stand, before and after this branch's changes, for 5, 8, 11 and 17 creatures, against the references at equal counts.
before = the measured seconds of curves.py (ours, by creatures alive); 17 is the 5-7 cell scaled by n^0.62. after = before x the ratio of a replay of our recorded stands: each second is worth
(creatures in reach)^0.62, times the dealer's cooldown factor (../i1903eu/gain.txt) while its major runs; the major goes at 70% within 8 yd of the tank (before; Adrenaline Rush 0.6 s after the stand, its measured second) or at 60% within 8 yd
of the tank or of one creature (after); a stand whose recorded major was on cooldown keeps ratio 1. Not counted: the melee members' wait on the stack, the area buffs that are up
before the pack, Primal Wrath's earlier Rip."""
from gate import *
from curves import table, W
from ahead_sim import mult, CD3
KI = {"Warrior-Arms": 1, "Druid-Feral": 0, "Rogue-Outlaw": 2}
DUR = {sp: CD3[KI[sp]][0] for sp in DPS}
CELLS = ((5, (5, 7)), (8, (8, 10)), (11, (11, 14)), (17, (15, 99)))
B = [(1, 4), (5, 7), (8, 10), (11, 14), (15, 99)]


def ratios(sp, lo, hi):
    """(0-10 s, 10-40 s) after / before over our stands with lo..hi creatures; share with the major ready"""
    R = [[], []]; ready = n = 0
    for q, p in P:
        peak = max(q.n[k] for k in range(15))
        if not lo <= peak <= hi: continue
        n += 1; ok = any(-3 <= t < 20 and x in M1[sp] for t, x in q.casts[sp]); ready += ok
        a, b = rule(p, "cluster", 60), .6 if sp == "Rogue-Outlaw" else rule(p, "tank", 70); k = KI[sp]
        def total(c, u, v):
            s = 0
            for t in range(u, v):
                if t >= min(q.end, dead(q, sp)): break
                r = reach(p, t) if t <= 15 else q.alive(t); r = max(0, min(r, q.alive(t) or 0))
                s += r ** .62 * (mult(k, r) if r and ok and c <= t < c + DUR[sp] else 1)
            return s
        for j, (u, v) in enumerate(((0, 10), (10, 40))):
            y = total(b, u, v)
            if y: R[j].append((total(a, u, v), y))
    return [sum(x for x, _ in r) / sum(y for _, y in r) if r else float("nan") for r in R], ready, n


if __name__ == "__main__":
    P = [(q, p) for q in G["ours"] if len(p := ourpack(q)) > 20]
    for sp in DPS:
        T = {g: table(sp, G[g]) for g in ("refs", "ours")}
        def cell(g, i, ws):
            v = [T[g][w, i] for w in ws]; s = sum(x[1] for x in v)
            # each window weighs its own length, so a cell with few late seconds is not read as an early one
            return (sum(x[0] / x[1] * (W[w][1] - W[w][0]) for w, x in zip(ws, v)) / sum(W[w][1] - W[w][0] for w in ws) / 1e3, s) if all(x[1] >= 3 for x in v) else (float("nan"), s)
        print(f"\n{sp}: k damage a second\n  creatures      0-10 s: references  before   after |  10-40 s: references  before   after | 0-40 s | stands with the major ready")
        for n, (lo, hi) in CELLS:
            i = B.index((lo, hi)); o = []; (r0, r1), ready, tot = ratios(sp, *((5, 99) if n in (11, 17) else (lo, hi)))
            for ws, r in (((2, 3, 4), r0), ((5, 6), r1)):
                a = cell("refs", i, ws)[0]; b = cell("ours", 1, ws)[0] * (17 / 6) ** .62 if n == 17 else cell("ours", i, ws)[0]
                o.append(f"{a:12.0f}{b:10.0f}{b * r:8.0f} (x{r:.3f})")
            v = [cell("ours", 1 if n == 17 else i, w)[0] for w in ((2, 3, 4), (5, 6))]; net = (v[0] * r0 * 10 + v[1] * r1 * 30) / (v[0] * 10 + v[1] * 30)
            print(f"  {n:3d}{'*' if n == 17 else ' '}      " + " | ".join(o) + f" | x{net:.3f} | {ready} of {tot}")
    print("\n* before = our 5-7 cell x (17 / 6)^0.62; ratios of 11 and 17 from all stands")
