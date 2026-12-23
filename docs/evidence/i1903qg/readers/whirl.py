"""whirl.py S.pkl PKLDIR_PO PKLDIR_NO: Bladestorms on trash with five or more alive: hits lost (ten whirls on the creatures alive at each whirl) by class: began off the pack (first two whirls under half), left it (over half, later under half),
cut short, the rest. M a key at the member's median hit. For `left` the movement owner and the member's orders inside."""
import sys, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; NM = S["26968381"].s["names"]; R = C.defaultdict(C.Counter); keys = C.Counter(); rows = []
for k, x in S.items():
    g = "log" if k[:2] not in D else k[:2] + ("+20" if x.s["lv"] == 20 else "+24"); keys[g] += 1
    h = sorted((d[0], d[5], d[3]) for d in x.s["d"] if d[1] == "Arms" and NM.get(d[2]) == "Bladestorm")
    mean = sum(v for _, _, v in h) / max(1, len(h)); P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")) if k[:2] in D else None; me = next((q for q, n in P["mem"].items() if n == "Arms"), None) if P else None
    for a, b in lib.spans([q[0] for q in h], 1.2):
        if x.inboss[int(a)] or len(x.alive[int(a)]) < 5: continue
        w = []
        for t, c, v in h:
            if a <= t <= b:
                if w and t - w[-1][0] <= .08: w[-1][1].add(c)
                else: w.append([t, {c}])
        f = [len(q & x.alive[int(t)]) / max(1, len(x.alive[int(t)])) for t, q in w]; lost = sum(len(x.alive[int(t)]) - len(q) for t, q in w); n = len(x.alive[int(b)]); short = max(0, 10 - len(w)) * n
        c = "began off" if st.mean(f[:2]) < .5 else "left" if min(f) < .5 else "rest"; R[g][c] += 1; R[g][c, "M"] += lost * mean / 1e6; R[g]["cut", "M"] += short * mean / 1e6; R[g]["cut"] += len(w) < 9; R[g]["n"] += 1
        if P and (c != "rest" or len(w) < 8):
            r = C.Counter()
            for e in P["ev"]:
                if a - .5 <= e[0] <= b + .5 and e[1] == me and (e[2] in ("owner", "avoid", "steer", "shelter", "knockback") or (e[2], e[3]) in (("controller", "order"), ("encounter", "walk"), ("encounter", "move_ability"), ("spacing", "posture"), ("rotation", "stop_cast"))):
                    p = e[4]; r[f"{e[2]}.{e[3]}:" + "/".join(str(p[z])[:30] for z in ("what", "why", "caller", "kind", "step", "state", "target_entry") if p.get(z))] += 1
            rows.append((lost + short, f"{k} {a:.0f}-{b:.0f} {c} whirls {len(w)} {[round(v, 1) for v in f]} of {n} | " + "; ".join(f"{q} {v}" for q, v in r.most_common(9))))
for g, r in R.items(): print(g, "| a key:", {c: f"{r[c] / keys[g]:.1f} ({r[c, 'M'] / keys[g]:.1f} M)" for c in ("n", "began off", "left", "cut", "rest")})
for l, s in sorted(rows, reverse=True): print(round(l), s)
