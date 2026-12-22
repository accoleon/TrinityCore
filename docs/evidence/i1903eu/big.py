"""big.py SPEC [LO]: a spec's abilities in the seconds with LO+ creatures alive (default 7) after the draw (from 80% of the fight's most alive on),
the member acting: k/s, casts/min, hits/min, k/hit; the reference 26582959, the other references together, and ours."""
import sys
from collections import defaultdict
import pack_lib as L
from abil import name
from pulls import fights
from specs import acts
spec = next(x for x in L.SPECS if sys.argv[1].lower() in x.lower()); LO = int(sys.argv[2]) if len(sys.argv) > 2 else 7
def rows(sides):
    ab = defaultdict(lambda: [0.0, 0]); cs = defaultdict(int); secs = 0
    for s in sides:
        if spec not in s.dmg: continue
        n = L.alive_at(s); ac = acts(s, spec); keep = {k for f in fights(s) for k in range(f["a"] + f["to_peak"], f["b"] + 1) if n.get(k, 0) >= LO and k in ac}; secs += len(keep)
        for t, sp, amt, tgt, crit, pet in s.dmg[spec]:
            if int(t) in keep: r = ab[name(sp, pet)]; r[0] += amt / 1e3; r[1] += 1
        for t, sp in s.casts[spec]:
            if int(t) in keep: cs[name(sp, 0)] += 1
    return ab, cs, max(secs, 1)
S = [rows([L.ref("26582959")]), rows([L.ref(r) for r in L.REFS if r != "26582959"]), rows([s for k in L.ARCH for s in L.ours(k)])]
print(f"{spec}, {LO}+ alive after the draw; seconds {[x[2] for x in S]}; k/s {[round(sum(v[0] for v in x[0].values()) / x[2]) for x in S]}; casts/min {[round(sum(x[1].values()) * 60 / x[2], 1) for x in S]}")
print(f"{'ability':30s} {'k/s: +24':>9s} refs ours | casts/min | hits/min | k/hit")
for a in sorted({a for x in S for a in list(x[0]) + list(x[1])}, key=lambda a: -max(x[0][a][0] / x[2] for x in S)):
    v = [[x[0][a][0] / x[2] for x in S], [x[1].get(a, 0) * 60 / x[2] for x in S], [x[0][a][1] * 60 / x[2] for x in S], [x[0][a][0] / max(1, x[0][a][1]) for x in S]]
    if max(v[0]) >= 6 or max(v[1]) >= 1.5:
        print(f"{a[:30]:30s} " + " | ".join(" ".join(f"{q:7.1f}" for q in w) for w in v))
