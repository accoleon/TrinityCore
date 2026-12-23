"""longgap.py S.pkl PKLDIR_PO PKLDIR_NO [MIN]: every gap of MIN s (7) or more without a cast of a member while eight or more are alive in trash combat, its distance to the tank and the commonest rows of the member inside it."""
import sys, pickle, math, bisect, collections as C; import lib
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; MIN = float(sys.argv[4]) if len(sys.argv) > 4 else 7
SK = {("damage", "taken"), ("heal", "projection"), ("metrics", "aura"), ("damage", "done"), ("timeline", "entry"), ("heal", "done")}
for k in sorted(S):
    if k[:2] not in D: continue
    x = S[k]; P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); g2 = {n: g for g, n in P["mem"].items()}; tk = sorted(x.s["pos"]["Blood"])
    near = lambda pos, t: (lambda j: pos[j] if pos and j < len(pos) else None)(bisect.bisect_left(pos, (t,)))
    for sp in ("Arms", "Elemental", "Subtlety", "Holy"):
        big = {i for i in x.trash if len(x.alive[i]) >= 8}; c = sorted(x.s["c"][sp]); ps = sorted(x.s["pos"][sp])
        for (a, s1), (b, s2) in zip(c, c[1:]):
            q = sum(1 for i in range(int(a) + 1, int(b)) if i in big)
            if b - a < MIN or q < 4 or any(s == sp and u < b and v > a for s, u, v in x.s["dead"]): continue
            r = C.Counter()
            for e in P["ev"]:
                if a <= e[0] < b and e[1] == g2[sp] and (e[2], e[3]) not in SK:
                    p = e[4]; r[f"{e[2]}.{e[3]}:" + "/".join(str(p[z])[:34] for z in ("what", "why", "caller", "result", "kind", "reason", "gate", "phase") if p.get(z))] += 1
            m = (a + b) / 2; u, v = near(ps, m), near(tk, m); dist = math.dist(u[1:], v[1:]) if u and v else -1
            print(f"{k} {sp} {a:.0f}-{b:.0f} ({b - a:.0f} s, {q} big) alive {len(x.alive[int(m)])} struck {sum(1 for i in range(int(a) + 1, int(b)) if x.dmg[sp][i])} tank {dist:.0f} yd |", "; ".join(f"{n} {v}" for n, v in r.most_common(9)))
