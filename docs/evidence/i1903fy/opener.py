"""opener.py: the second clock (the stand begins when 70% of its peak is alive) and what each side does in the first 10 s: damage per second by second, and the
time of the first cast of each major and area cast from the stand; ours and the references, stands with a peak of 8 and more."""
from curve import *
def reclock(s):
    """the stand with its zero at the first second with 70% of the peak alive; None when under 5 s are left"""
    k = next((j for j in range(s.len) if s.n[j] >= .7 * s.peak), 0); q = Stand(); q.q, q.S, q.len, q.peak, q.boss = s.q, s.S + k, s.len - k, s.peak, s.boss
    q.n = {j - k: v for j, v in s.n.items() if j >= k}; q.dmg = [(x[0] - k, *x[1:]) for x in s.dmg if x[0] >= k]; q.casts = [(c[0] - k, *c[1:]) for c in s.casts if c[0] - k >= -5]; q.k = k; return q if q.len >= 5 else None
if __name__ == "__main__":
    from split import N
    for spec in FULL:
        a0 = AP[spec] or med([r.ap for r in ref_runs(spec)])
        A = [t for r in ref_runs(spec) for s in stands(r) if (t := reclock(s))]; B = [t for r in our_runs(spec) for s in stands(r) if (t := reclock(s))]
        print(f"\n{spec}: clock at 70% of the peak alive, {med([s.k for s in A]):.0f} s (references) and {med([s.k for s in B]):.0f} s (ours) after the player's first area hits")
        for lo, hi in ((0, 10), (10, 40)):
            W = [(n, d * a0 / s.q.ap, s, l) for n, d, s, l in windows(A, lo, hi) if n >= 3.5]; O = [w for w in windows(B, lo, hi) if w[0] >= 3.5]; f, g = fit(W), fit(O)
            print(f"  {lo}-{hi} s: " + "; ".join(f"{n} creatures {at(f, n):.0f} / {at(g, n):.0f} = {at(g, n) / at(f, n):.2f}" for n in (5, 8, 11, 17)) + f" (exponents {f[1]:.2f}, {g[1]:.2f}; windows {len(W)}, {len(O)})")
        for nm, X in (("references", [s for s in A if s.peak >= 8]), ("ours", [s for s in B if s.peak >= 8])):
            print(f"  {nm}, {len(X)} stands of 8+: k/s by second 0-9: " + " ".join(f"{med([sum(x[2] for x in s.dmg if j <= x[0] < j + 1) * (a0 / s.q.ap if s.q.ref else 1) / 1e3 for s in X if s.len > j]):.0f}" for j in range(10)))
            C = defaultdict(list)
            for s in X:
                seen = set()
                for c in s.casts:
                    m = N.get(c[1])
                    if m not in seen and c[0] < 15: seen.add(m); C[m].append(c[0])
            print("     first cast (share of stands, median s): " + ", ".join(f"{m} {len(v) / len(X):.0%} {med(v):.1f}" for m, v in sorted(C.items(), key=lambda z: med(z[1])) if len(v) >= .25 * len(X)))
