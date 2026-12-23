"""away.py S.pkl PKLDIR_PO PKLDIR_NO [KEYPREFIX]: stretches (6 s or more) in which a dealer on trash is far, idle or on an errand (causes.py's classes, the draw left out), the damage lost there at its own rate, and its commonest rows."""
import sys, pickle, collections as C; sys.argv, A = [sys.argv[0], sys.argv[1], sys.argv[2], sys.argv[3]], sys.argv
import io, contextlib
with contextlib.redirect_stdout(io.StringIO()): import causes as Z
import lib; D = {"po": A[2], "no": A[3]}; pre = A[4] if len(A) > 4 else ""; out = []
own = {}
for g, L in Z.T.items():
    r = Z.rates(L)[0]
    for x, z in L: own[id(x)] = r
for g, L in Z.T.items():
    for x, z in L:
        k = Z.N[id(x)]
        if k[:2] not in D or not k.startswith(pre): continue
        P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); gid = {n: q for q, n in P["mem"].items()}
        for sp in lib.DEALERS:
            t = [i for i, w in z[sp].items() if w not in ("active", "far draw", "dead")]
            for a, b in lib.spans(t, 3):
                q = [i for i in t if a <= i <= b]
                if len(q) < 6: continue
                l = sum(own[id(x)].get((sp, Z.b_of(len(x.alive[i]))), 0) - x.dmg[sp][i] for i in q) / 1e6; r = C.Counter()
                for e in P["ev"]:
                    if a - 1 <= e[0] <= b + 1 and e[1] == gid[sp] and e[2] not in ("damage", "heal", "metrics", "carry", "timeline"):
                        p = e[4]; r[f"{e[2]}.{e[3]}:" + "/".join(str(p[v])[:44] for v in ("what", "why", "caller", "result", "kind", "step", "reason", "gate", "spell") if p.get(v))] += 1
                out.append((l, f"{k} {sp} {a}-{b} {len(q)} s, lost {l:.0f} M, alive {sum(len(x.alive[i]) for i in q) / len(q):.0f} | {dict(C.Counter(z[sp][i] for i in q))} | " + "; ".join(f"{n} {v}" for n, v in r.most_common(8))))
for l, s in sorted(out, reverse=True): print(s)
