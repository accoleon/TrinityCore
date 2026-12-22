"""first.py: the first gather by 10 s from its stand: damage a second (M) and creatures alive, the reference 26582959 and our +24 parties; and what each side's tank does next.
The stand: ours the chain's `stand`, the reference's 37 s (the last of its first packs is hit at 35, ../i1903ex/ref.txt)."""
import collections, os, sys, importlib.util, statistics as st
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../i1903ex")); import clock
import state as S
def rows(name, F, dps, z, extra=""):
    print(f"{name:22s}", " ".join(f"{sum(dps.get(t, 0) for t in range(z + a, z + a + 10)) / 1e7:4.1f}/{sum(f[0] <= z + a + 5 <= f[1] for f in F):<2d}" for a in range(-20, 130, 10)), extra)
print(f"{'s from the stand':22s}", " ".join(f"{a:7d}" for a in range(-20, 130, 10)))
r = clock.ref(["26582959"]); r = next(iter(r)) if not isinstance(r, tuple) else r
F, dps = next(x for x in r if isinstance(x, dict) and not isinstance(x, collections.Counter)), next(x for x in r if isinstance(x, collections.Counter))
rows("reference +24", [f[:2] for f in F.values()], dps, 37)
for n, q in S.parties().items():
    D = collections.Counter()
    for u, (e, sp, a, z, dead, dm) in q.p["dmg"].items():
        if e not in S.SUMMONS:
            for s, x, *_ in dm: D[int(s)] += x
    stand = next((s for s, d in q.p["chain"] if "stand" == d["result"]), None) or (q.p["stand_pack"] and next((s for s, d in q.p["stand_pack"] if d["stand"]), 40)) or 40
    w = [s for s, *_ in q.p["deaths"] if s < stand + 130]
    rows(f"{n} +{q.p['level']} stand {stand:.0f}", [(c["a"], c["z"]) for c in q.cr.values() if c["entry"] not in S.SUMMONS and c["spawn"]], D, int(stand), f"deaths {len(w)}" + (f" first {w[0] - stand:.0f}" if w else ""))
