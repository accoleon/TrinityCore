"""burst.py SPEC [LO HI [MIN]]: the abilities of a spec LO-HI s after the stack (80% of the most alive) in fights with MIN+ alive at once:
k a second per living creature, hits a second, casts, k a hit, crit; ours until the first death and split by fights begun before 60 s."""
import sys
from collections import defaultdict
import pack_lib as L
from pulls import fights
from abil import name


def win(sides, spec, lo, hi, mn, early):
    ab = defaultdict(lambda: [0.0, 0, 0]); cs = defaultdict(int); secs = al = nf = 0
    for s in sides:
        if spec not in s.dmg:
            continue
        n = L.alive_at(s)
        for f in fights(s):
            if f["peak"] < mn or (early is not None and (f["a"] < 60) != early):
                continue
            t0 = f["a"] + f["to_peak"]; a, b = t0 + lo, min([t0 + hi, f["b"] + 1] + [t - 1 for g, t in s.deaths if f["a"] <= t])
            if b - a < 3:
                continue
            nf += 1; secs += b - a; al += sum(n.get(int(k), 0) for k in range(int(a), int(b)))
            for x in s.dmg[spec]:
                if a <= x[0] < b:
                    r = ab[name(x[1], x[5])]; r[0] += x[2]; r[1] += 1; r[2] += bool(x[4])
            for t, sp in s.casts[spec]:
                if a <= t < b:
                    cs[name(sp, 0)] += 1
    return ab, cs, secs, al / max(secs, 1), nf


if __name__ == "__main__":
    spec = next(x for x in L.SPECS if sys.argv[1].lower() in x.lower())
    lo, hi, mn = (list(map(int, sys.argv[2:5])) + [0, 25, 10][len(sys.argv) - 2:])[:3]
    refs = [L.ref(x) for x in L.REFS if spec in L.ref(x).dmg]
    ours = [s for k in L.ARCH for s in L.ours(k)]
    cols = [("26582959", win(refs[:1], spec, lo, hi, mn, None))] + ([("other refs", win(refs[1:], spec, lo, hi, mn, None))] if refs[1:] else []) \
        + [("ours first", win(ours, spec, lo, hi, mn, True)), ("ours later", win(ours, spec, lo, hi, mn, False))]
    print(f"{spec}, {lo}-{hi} s after the stack, {mn}+ alive at once. k/s | hits/s | casts/min | k/hit | crit")
    print(" " * 30 + "".join(f"{f'{l}: {c[4]} f, {c[2]:.0f} s, {c[3]:.1f} alive':>42s}" for l, c in cols))
    keys = {k for _, c in cols for k in list(c[0]) + list(c[1])}
    val = lambda c, k: c[0].get(k, [0])[0] / max(c[2], 1)
    for k in sorted(keys, key=lambda k: -max(val(c, k) for _, c in cols)):
        if max(val(c, k) for _, c in cols) < 5000 and max(c[1].get(k, 0) * 60 / max(c[2], 1) for _, c in cols) < 1:
            continue
        print(f"{k[:29]:30s}" + "".join(f"{val(c, k) / 1e3:10.0f} |{c[0].get(k, [0, 0])[1] / max(c[2], 1):5.1f} |{c[1].get(k, 0) * 60 / max(c[2], 1):5.1f} |{val(c, k) * c[2] / max(c[0].get(k, [0, 1])[1], 1) / 1e3:6.0f} |{c[0].get(k, [0, 1, 0])[2] / max(c[0].get(k, [0, 1])[1], 1):4.2f}" for _, c in cols))
    print(f"{'sum':30s}" + "".join(f"{sum(v[0] for v in c[0].values()) / max(c[2], 1) / 1e3:10.0f} |{sum(v[1] for v in c[0].values()) / max(c[2], 1):5.1f} |{sum(c[1].values()) * 60 / max(c[2], 1):5.1f} |" + " " * 13 for _, c in cols))
