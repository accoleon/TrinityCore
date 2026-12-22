"""specs.py: per spec, k damage a second while the member acts (a cast or a hit within 3 s), creatures hit in the second, by creatures alive.
Usage: specs.py"""
from collections import defaultdict
import pack_lib as L
BANDS = ((1, 1), (2, 3), (4, 6), (7, 10), (11, 30))


def acts(s, spec):
    k = set()
    for x in s.dmg.get(spec, ()):
        if x[1] not in (124255,):
            k.update(range(int(x[0]) - 2, int(x[0]) + 3))
    c = set()
    for t, _ in s.casts.get(spec, ()):
        c.update(range(int(t) - 3, int(t) + 4))
    return k & c if c else k


def table(sides, spec):
    b = defaultdict(lambda: [0, 0.0, 0, 0])
    for s in sides:
        if spec not in s.dmg:
            continue
        n = L.alive_at(s); d = defaultdict(float); hit = defaultdict(set); a = acts(s, spec)
        for t, sp, amt, tgt, *_ in s.dmg[spec]:
            d[int(t)] += amt; hit[int(t)].add(tgt)
        for k, v in n.items():
            for i, (lo, hi) in enumerate(BANDS):
                if lo <= v <= hi:
                    b[i][3] += 1
                    if k in a:
                        b[i][0] += 1; b[i][1] += d.get(k, 0); b[i][2] += len(hit.get(k, ()))
    return b


def line(label, b):
    print(f"  {label:24s}" + " ".join(f"{b[i][1] / b[i][0] / 1e3:6.0f}/{b[i][2] / b[i][0]:4.1f}/{b[i][0] / b[i][3]:4.2f}/{b[i][0]:5d}" if b[i][0] >= 5 else " " * 24 for i in range(len(BANDS))))


if __name__ == "__main__":
    ours = {k: L.ours(k) for k in L.ARCH}
    print("k damage a second / creatures hit a second / share of the seconds the member acts / seconds; by creatures alive " + str(BANDS))
    for spec in L.SPECS:
        print(spec)
        for sel in L.REFS:
            s = L.ref(sel)
            if spec in s.dmg:
                line(s.label, table([s], spec))
        for k in ("dd5", "df3", "dg2", "dg6", "dj"):
            line("ours " + k, table(ours[k], spec))
        line("ours all", table([s for v in ours.values() for s in v], spec))
