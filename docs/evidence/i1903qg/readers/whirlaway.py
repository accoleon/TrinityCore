"""whirlaway.py S.pkl PKLDIR_PO PKLDIR_NO: Bladestorms on trash with five or more alive whose first two whirls strike half the pack or more: did the escort order (`UpdateCasterEscort` claims the feet, or an escort order is accepted) come inside, and
the M of whirl hits lost after it, against those without one. A key."""
import sys, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; NM = S["26968381"].s["names"]; R = C.defaultdict(C.Counter); keys = C.Counter(); rows = []
for k, x in S.items():
    if k[:2] not in D: continue
    g = k[:2] + ("+20" if x.s["lv"] == 20 else "+24"); keys[g] += 1; P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); me = next(q for q, n in P["mem"].items() if n == "Arms")
    h = sorted((d[0], d[5], d[3]) for d in x.s["d"] if d[1] == "Arms" and NM.get(d[2]) == "Bladestorm"); mean = st.mean(v for _, _, v in h); E = [e for e in P["ev"] if e[1] == me and (e[2], e[3]) == ("owner", "claim") and "Escort" in str(e[4].get("caller"))]
    for a, b in lib.spans([q[0] for q in h], 1.2):
        if x.inboss[int(a)] or len(x.alive[int(a)]) < 5: continue
        w = []
        for t, c, v in h:
            if a <= t <= b:
                if w and t - w[-1][0] <= .08: w[-1][1].add(c)
                else: w.append([t, {c}])
        f = [len(q & x.alive[int(t)]) / max(1, len(x.alive[int(t)])) for t, q in w]
        if st.mean(f[:2]) < .5: continue
        s = next((e[0] for e in E if a <= e[0] <= b), None); c = "escort" if s else "none"; at = s or a; lost = sum(len(x.alive[int(t)]) - len(q) for t, q in w if t >= at) + max(0, 10 - len(w)) * len(x.alive[int(b)]) * bool(s)
        R[g][c] += 1; R[g][c, "M"] += lost * mean / 1e6
        if s: rows.append(f"{k} {a:.1f}-{b:.1f} escort at {s:.1f}, whirls {len(w)} {[round(v, 1) for v in f]}, lost {lost * mean / 1e6:.1f} M")
for g, r in R.items(): print(g, "a key:", {c: f"{r[c] / keys[g]:.1f} casts, {r[c, 'M'] / keys[g]:.1f} M" for c in ("escort", "none")})
print("\n".join(rows))
