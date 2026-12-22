"""sizes.py: the candidates of the first gather of Den of Nalorakk (route pulls 1-8) with the rows of the recorded waves, base build against this one: `kill/first end/chance`, and which is taken. Then one row moved at a time,
and the packs of route pulls 10-12 alone. The members as they stood at the decision (health before the party buffs of the fight), the seeded model; a pack's arrival as `BotGatherCapacity::Choose` walks it."""
import math
from lib import *
P = {"1": (4272.04, -5002.79), "2": (4339.36, -5022.93), "3": (4317.15, -5064.74), "4": (4259.05, -5051.42), "5": (4315.25, -5117.12), "6": (4290.25, -5045.38), "7": (4297.48, -5108.5), "8.0": (4299.31, -5045.44), "8.1": (4314.99, -5068.4)}
A = {"1": [GATHERER] * 2, "2": [GATHERER] * 2, "3": [GATHERER], "4": [MATRIARCH, YEARLING, YEARLING], "5": [MATRIARCH, STRIKER, STRIKER, YEARLING, YEARLING], "6": [GATHERER], "7": [SPIRIT], "8.0": [TENDER], "8.1": [STRIKER]}
C = [["1"], ["1", "2"], ["1", "2", "3", "8.1"], ["1", "2", "3", "4", "8.1"], ["1", "2", "3", "4", "5", "8.1"], ["1", "2", "3", "4", "5", "6", "8.1"], ["1", "2", "3", "4", "5", "6", "7", "8.1"], ["1", "2", "3", "4", "5", "6", "7", "8.0", "8.1"]]
LATE = {"10": [YEARLING, YEARLING, GATHERER, TENDER, MATRIARCH], "11": [YEARLING] * 4 + [MATRIARCH, SPIRIT, TENDER, GATHERER], "12": [GATHERER] * 2 + [TENDER] * 2, "10+11": [YEARLING] * 6 + [GATHERER] * 2 + [TENDER] * 2 + [MATRIARCH] * 2 + [SPIRIT]}
def rows_of(d):
    r = {e: list(v) for e, v in SEED.items()}
    for e, (t, o, s, dr) in d.items(): r[e] = [t, o, s, SEED[e][3], dr]
    return r
ROWS = {"seeds": rows_of({}),
    "after run 6": rows_of({241808: (119331, 0, 0, 189599), 241809: (28500, 0, 0, 140845), 241813: (85886, 19550, 512677, 500181), 241814: (57342, 0, 260833, 450853), 241816: (87033, 85779, 1106279, 564556), 245855: (127777, 166896, 1279431, 908936)}),
    "after run 7": rows_of({241808: (116616, 0, 0, 184182), 241809: (28885, 0, 0, 136821), 241813: (80796, 17715, 516245, 507429), 241814: (56281, 0, 240769, 436981), 241816: (80946, 82985, 1040635, 545411), 245855: (146217, 167444, 1279915, 900512)}),
    "after run 9": rows_of({241808: (135393, 0, 0, 163370), 241809: (29180, 482, 18851, 142542), 241813: (72828, 15567, 575783, 545060), 241814: (72464, 0, 230788, 402793), 241816: (68932, 72437, 1093720, 539520), 245855: (134549, 163453, 1291982, 913948)})}
MEMBERS = (1145254, 953720, 1000480, 909900)
def lay(c):
    w, last, t = 0.0, None, []
    for u in c: w += math.dist(last, P[u]) if last else 0; last = P[u]; t += [(e, w / 8) for e in A[u]]
    return t, max(13.0, w / 8 + 4)
def ask(L, R, t, draw, reach, k=1.0, lust=True):
    setup(L, k); tt = [y for e, s in t for y in (HP[e] * k, e, R[e][0] * k, R[e][1] * k, (R[e][2] or 10 * R[e][1]) * k, s, R[e][3], max(R[e][4], 0) * k, 0)]; b = [1, 1464012, 1464012, reach, 1] + [y for m in MEMBERS for y in (0, m, m, .25, 1)]
    a = arr([draw, 1031342, .45, int(lust), .5, 1 if lust else .34, 201535]); K, S = D(), D(); sv = (D * 5)(); i = L.ask(len(t), arr(tt), 5, arr(b), a, K, S, sv); return K.value, (sv[i] if i >= 0 else -1), L.chance(len(t), arr(tt), 5, arr(b), a, .25) if L is N else None
B, N = BEFORE(), NOW()
def line(L, R, reach, k=1.0):
    o, taken = [], 0
    for c in C:
        t, dr = lay(c); K, s, p = ask(L, R, t, dr, reach, k); ok = K >= 0 and s < 0; o.append(f"{len(t)}:{K:.0f}/{'inf' if s < 0 else round(s, 1)}" + (f"/{100 * p:.0f}%" if p is not None else "") + ("+" if ok else "-"))
        if not ok: break
        taken = len(t)
    return f"takes {taken:2d} | " + " ".join(o)
if __name__ == "__main__":
    for nm, R in ROWS.items(): print(f"+24 {nm:12s} base {line(B, R, .28)}\n{'':16s} now  {line(N, R, .37)}")
    for lv in (20, 15, 10): print(f"+{lv} seeds       base {line(B, ROWS['seeds'], .28, mult(lv) / mult(24))}\n{'':16s} now  {line(N, ROWS['seeds'], .37, mult(lv) / mult(24))}")
    print("one row of 'after run 6' replaced by 'after run 7': what changes in the sizes taken")
    for L, r, nm in ((B, .28, "base"), (N, .37, "now")):
        ref = line(L, ROWS["after run 6"], r); print(f"   {nm}: {ref}")
        for e in (241808, 241809, 241813, 241816):
            for j, f in enumerate(("tank_dps", "other_dps", "other_spike", "spike_from_s", "other_drop")):
                R = {x: list(v) for x, v in ROWS["after run 6"].items()}; R[e][j] = ROWS["after run 7"][e][j]; x = line(L, R, r)
                if x[:9] != ref[:9]: print(f"      {e} {f} {ROWS['after run 6'][e][j]:.0f} -> {R[e][j]:.0f}: {x}")
    print("every rate of the seeds times x:", " | ".join(f"{x}: {line(N, {e: [v[0] * x, v[1] * x, *v[2:]] for e, v in ROWS['seeds'].items()}, .37)[:9]}" for x in (.7, .8, .9, 1.0, 1.1, 1.2, 1.3)))
    for nm, es in LATE.items(): print(f"route pull {nm:5s} alone, {len(es)} creatures, chance now:", " ".join(f"+{lv} {100 * ask(N, ROWS['seeds'], [(e, 0.0) for e in es], 13.0, .37, mult(lv) / mult(24), False)[2]:.0f}%" for lv in (20, 24)))
    for k in (9, 14): print(f"the first {k} creatures at +24, the stand at s: chance now:", " ".join(f"{dr}: {100 * ask(N, ROWS['seeds'], [(e, min(s, dr)) for e, s in next(lay(c)[0] for c in C if len(lay(c)[0]) == k)], dr, .37)[2]:.0f}%" for dr in (13, 17, 21, 27, 33)))
    after = {l.split()[0]: l.split() for l in open(HERE.parent / "rows-after-wave1.txt") if l[0].isdigit() and float(l.split()[5]) > 60}; R = {e: list(v) for e, v in SEED.items()}
    for e, x in after.items():
        if int(e) in R: R[int(e)][:3] = [float(x[2]), float(x[3]), float(x[4])]
    print(f"+24 the rows wave 1 left  now  {line(N, R, .37)}")
