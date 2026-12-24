"""keycmp.py A=keys.txt[,..] B=keys.txt[,..]: the per-key tables of `i1903cm-focus/readers/keys.py`, each side pooled over its waves; mean a side and
the chance of a difference as large when the keys are dealt to the sides at random (20000 deals)."""
import ast, sys, random, statistics as st
S = {}
for a in sys.argv[1:]:
    n, f = a.split("=", 1); S[n] = [ast.literal_eval(l) for x in f.split(",") for l in open(x) if l.startswith("{'key'")]
first = lambda d: next((x for x in d["av"] if x[2] == "dead"), None)
sh = lambda k: lambda d: d["share"].get(k, 0) if d["n"] else None
F = {"life of the first Avatar killed s": lambda d: first(d) and first(d)[1], "casts on the Avatar %": sh("Avatar"), "casts on tombs %": sh("Tomb"),
     "casts on Terra Rumblers %": sh("Terra"), "casts on Frigid Maulers %": sh("Mauler"), "party damage M/10 s from 200 s": lambda d: d["dmg10"],
     "tomb median s": lambda d: d["tm"], "tombs > 7.5 s": lambda d: d["over75"], "deaths": lambda d: d["deaths"], "wipes": lambda d: d["wipes"],
     "forces 300 s": lambda d: d["f300"], "forces 420 s": lambda d: d["f420"]}
(na, A), (nb, B) = S.items(); r = random.Random(1); print(na, len(A), "keys;", nb, len(B), "keys")
for n, f in F.items():
    x, y = [v for v in map(f, A) if v is not None], [v for v in map(f, B) if v is not None]; d = abs(st.mean(x) - st.mean(y)); z = x + y; h = 0
    for _ in range(20000):
        r.shuffle(z); h += abs(sum(z[:len(x)]) / len(x) - sum(z[len(x):]) / len(y)) >= d - 1e-9
    print(f"{n:36s} {na} {st.mean(x):7.1f} (n {len(x)})  {nb} {st.mean(y):7.1f} (n {len(y)})  chance {h/20000:.3f}")
