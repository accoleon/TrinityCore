"""caps.py [SPEC]: area abilities by creatures struck at once (hits of one ability within 60 ms on different creatures): largest count seen,
strikes, k a hit (non-critical mean) at 1-2, 3-5, 6-8, 9-12, 13+ creatures; reference(s) and ours. A target cap shows as the largest count,
a reduction past a cap as a falling k a hit."""
import statistics as st, sys
from collections import defaultdict
import pack_lib as L
from abil import name
B = ((1, 2), (3, 5), (6, 8), (9, 12), (13, 40))


def strikes(sides, spec):
    out = defaultdict(list)
    for s in sides:
        by = defaultdict(list)
        for x in sorted(s.dmg.get(spec, ())):
            by[name(x[1], x[5])].append(x)
        for ab, xs in by.items():
            cur, seen = [], set()
            for x in xs:
                if cur and (x[0] - cur[0][0] > .06 or x[3] in seen):
                    out[ab].append(cur); cur, seen = [], set()
                cur.append(x); seen.add(x[3])
            if cur:
                out[ab].append(cur)
    return out


def cells(v):
    r = []
    for lo, hi in B:
        h = [x[2] for c in v if lo <= len(c) <= hi for x in c if not x[4]]
        r.append(f"{st.mean(h) / 1e3:6.1f}({sum(lo <= len(c) <= hi for c in v):5d})" if len(h) >= 5 else " " * 13)
    return " ".join(r)


if __name__ == "__main__":
    for spec in [x for x in L.SPECS if len(sys.argv) < 2 or sys.argv[1].lower() in x.lower()]:
        refs = [(k, strikes([L.ref(k)], spec)) for k in L.REFS if spec in L.ref(k).dmg]
        o = strikes([s for k in L.ARCH for s in L.ours(k)], spec)
        print(spec + " " * 24 + " ".join(f"{f'{a}-{b}':>13s}" for a, b in B))
        for ab in sorted(o, key=lambda a: -sum(x[2] for c in o[a] for x in c)):
            if max(len(c) for c in o[ab]) < 3 and max([len(c) for _, r in refs for c in r.get(ab, [])] or [0]) < 3:
                continue
            for k, r in refs[:3]:
                if ab in r:
                    print(f"  {ab[:26]:26s} {k[:8]} max {max(len(c) for c in r[ab]):2d} {cells(r[ab])}")
            print(f"  {ab[:26]:26s} ours     max {max(len(c) for c in o[ab]):2d} {cells(o[ab])}")
