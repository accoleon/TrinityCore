"""outcomes.py: projected first end against recorded first death for every recorded gather, before (../i1903gf) and now; each half judged with the drops of the other half alone, then all with the seeds.
Then by what the gather held and who died first, and the seconds between the projected end and the recorded death."""
import seeds
from model import *
F = [f for f, _ in CASES]; A, B = BEFORE(), NOW(); half = [seeds.table(ALL(), h)[0] for h in (0, 1)]
T0, T1 = (dict(NEW, drop={e: asym(h[e if e != 245752 else 241816]) for e in NEW["drop"]}) for h in half)
for h, T in ((0, T0), (1, T1)): print(f"drops of half {h}, k:", {NAME[e]: round(v / 1e3) for e, v in T["drop"].items()})
print("drops of all, k (the seeds):", {NAME[e]: round(v / 1e3) for e, v in NEW["drop"].items()})
R = {}
for nm, C, P in (("half 1, drops of half 0", [x for x in CASES if x[0]["half"] == 1], T0), ("half 0, drops of half 1", [x for x in CASES if x[0]["half"] == 0], T1), ("all, the seeds", CASES, NEW)):
    R["before"] = [run(A, c, OLD) for f, c in C]; R["now"] = [run(B, c, P) for f, c in C]
    for v in R: show(f"{nm}, {v}", score(C, R[v]))
print("+24, all: what the gather held; a death, foreseen before / now; nobody died, refused before / now")
g = collections.defaultdict(lambda: [0] * 6); dt = {v: [] for v in R}
for (f, c), a, b in zip(CASES, R["before"], R["now"]):
    if f["level"] != 24: continue
    k = ("a Spirit" if any(t[1] == 245855 for t in c["tg"]) else "no Spirit") + (", 8+" if len(c["tg"]) >= 8 else ", 1-7"); e = [x[0] is None or x[1] is not None for x in (a, b)]; d = bool(f["deaths"]); w = g[k + ((", the tank died first" if f["role"][f["deaths"][0][1]] == "t" else ", another died first") if d else ", nobody died")]
    w[0] += 1; w[1] += e[0]; w[2] += e[1]
    for v, x in (("before", a), ("now", b)):
        if d and x[1] is not None: dt[v].append(x[1] - f["deaths"][0][0])
for k in sorted(g): print(f"   {k:38s} {g[k][0]:3d}: an end projected {g[k][1]:3d} / {g[k][2]:3d}")
for v in dt: print(f"   projected end less recorded first death, s, {v}: 10/50/90% " + "/".join("%.0f" % x for x in q(dt[v], .1, .5, .9)))
