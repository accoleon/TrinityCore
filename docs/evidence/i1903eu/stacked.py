"""stacked.py: the big fights only (10 or more alive at once): party and spec damage a second by seconds from the moment 80% of the most are
alive, with the mean number alive; ours until the first member's death. Usage: stacked.py [MIN]"""
import sys
from collections import defaultdict
import pack_lib as L
from pulls import fights
MIN = int(sys.argv[1]) if len(sys.argv) > 1 else 10
BINS = [(-20, 0), (0, 5), (5, 10), (10, 15), (15, 20), (20, 30), (30, 40), (40, 60), (60, 90)]


def prof(sides, cut):
    out = defaultdict(lambda: [0, 0, defaultdict(float)]); nf = 0
    for s in sides:
        n = L.alive_at(s)
        for f in fights(s):
            if f["peak"] < MIN or s.hi - f["b"] < 0:
                continue
            nf += 1
            t0 = f["a"] + f["to_peak"]; end = f["b"]
            if cut:
                end = min([end] + [int(t) - 3 for _, t in s.deaths if f["a"] <= t <= f["b"]])
            for i, (lo, hi) in enumerate(BINS):
                for k in range(max(f["a"], t0 + lo), min(end + 1, t0 + hi)):
                    out[i][0] += 1; out[i][1] += n.get(k, 0)
            for spec, rows in s.dmg.items():
                for x in rows:
                    if f["a"] <= x[0] < end + 1:
                        for i, (lo, hi) in enumerate(BINS):
                            if t0 + lo <= int(x[0]) < t0 + hi:
                                out[i][2][spec] += x[2]
    return out, nf


def show(label, p):
    out, nf = p
    print(f"{label} ({nf} fights)")
    print("  alive        " + " ".join(f"{out[i][1] / out[i][0]:6.1f}" if out[i][0] else "      " for i in range(len(BINS))))
    print("  s a fight    " + " ".join(f"{out[i][0] / nf:6.1f}" if out[i][0] else "      " for i in range(len(BINS))))
    for sp in sorted({k for v in out.values() for k in v[2]}) + [None]:
        print(f"  {(sp or 'party').split('-')[-1]:12s} " + " ".join(f"{(out[i][2][sp] if sp else sum(out[i][2].values())) / out[i][0] / 1e3:6.0f}" if out[i][0] >= 3 else "      " for i in range(len(BINS))))


if __name__ == "__main__":
    print("k a second; seconds from the stack " + " ".join(f"{a}..{b}" for a, b in BINS))
    for sel in L.REFS:
        s = L.ref(sel)
        for f in fights(s):
            pass
        show(s.label, prof([s], False))
    show("ours, until the first death", prof([s for k in L.ARCH for s in L.ours(k)], True))
