"""effect.py: the Feral's damage a second at 5, 8, 11 and 17 creatures before and after Primal Wrath's Rip reaches every creature it strikes.
Our archives, each window's damage split by ability: Rip x (references' share of creature-seconds with Rip / ours, uptime.py); the Primal Wrath casts above the references' cadence in the same window become
Ravage or Ferocious Bite with their Rampant Ferocity at our own mean damage a cast. Not counted: more Apex Predator's Craving from more Rip ticks, and stands whose clock differs."""
import re
from curve import *
COV = {(5, 7): (.74, .89), (8, 12): (.75, .92), (13, 99): (.75, .93)}   # 13+: ours has three stands, the 8-12 share is used
O_ = [s for r in our_runs("Feral") for s in stands(r)]; a0 = AP["Feral"] or med([r.ap for r in ref_runs("Feral")])
R_ = [s for r in ref_runs("Feral") for s in stands(r)]
def cadence(lo, hi, b):
    n = T = 0
    for a, d, s, l in windows(R_, lo, hi):
        if bin_of(a) == b: T += l; n += sum(lo <= c[0] < min(hi, s.len) and c[1] == 285381 for c in s.casts)
    return n * 60 / T
def gain(lo, hi, b):
    use = b if b != (13, 99) else (8, 12); D = defaultdict(float); C = defaultdict(int); T = 0
    for n, d, s, l in windows(O_, lo, hi):
        if bin_of(n) != use: continue
        T += l
        for x in s.dmg:
            if lo <= x[0] < min(hi, s.len): D[x[1]] += x[2]
        for c in s.casts:
            if lo <= c[0] < min(hi, s.len): C[c[1]] += 1
    tot = sum(D.values()); bites = C[22568] + C[441591] + C[441585]; bite = (D[22568] + D[441591] + D[391710] + D[441812]) / max(1, bites); pw = D[285381] / max(1, C[285381])
    freed = max(0, C[285381] - cadence(lo, hi, b) * T / 60)
    return D[1079] / tot * (COV[b][1] / COV[b][0] - 1), freed * (bite - pw) / tot, T
print("Feral, k damage a second: reference lower quarter / median / upper quarter | ours before -> after (Rip on every creature, finishers freed)")
for lo, hi in ((0, 10), (10, 40)):
    W = ref_windows("Feral", lo, hi, a0); O = [w for w in windows(O_, lo, hi) if w[0] >= 3.5]; f, g = fit(W), fit(O); res = [math.log(d) - f[0] - f[1] * math.log(n) for n, d, s, l in W]
    for n in (5, 8, 11, 17):
        m, o = at(f, n), at(g, n); r, p, T = gain(lo, hi, bin_of(n))
        print(f"  {lo:2d}-{hi} s {n:2d} creatures: {m * math.exp(med(res, .25)):5.0f} / {m:5.0f} / {m * math.exp(med(res, .75)):5.0f} | {o:5.0f} -> {o * (1 + r + p):5.0f}  (+{100 * r:.1f}%, {100 * p:+.1f}%; {T:.0f} s of ours)")
