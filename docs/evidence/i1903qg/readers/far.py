"""far.py S.pkl: seconds with eight or more alive in trash combat by a member's distance to the tank (within 15 yd, 15-40, over 40, unknown when no position within 4 s), k/s in each; waves with more than 8 s of a dealer over 40 yd."""
import sys, math, bisect, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); N = {id(v): k for k, v in S.items()}
def at(p, t):
    j = bisect.bisect_left(p, (t,)); c = [q for q in p[max(0, j - 1):j + 1] if abs(q[0] - t) <= 4]
    if len(c) == 2 and c[1][0] > c[0][0]: f = (t - c[0][0]) / (c[1][0] - c[0][0]); return [c[0][1] + f * (c[1][1] - c[0][1]), c[0][2] + f * (c[1][2] - c[0][2])]
    return c[0][1:] if c else None
W = []
for sp in ("Holy",) + lib.DEALERS:
    print(sp)
    for k, ss in G.items():
        n = C.Counter(); D = C.Counter()
        for x in ss:
            p = {q: sorted(x.s["pos"][q]) for q in (sp, "Blood")}; far = []
            for i in x.trash:
                if len(x.alive[i]) < 8: continue
                a, b = at(p[sp], i), at(p["Blood"], i); d = math.dist(a, b) if a and b else None; c = "?" if d is None else "<15" if d < 15 else "15-40" if d < 40 else ">40"
                n[c] += 1; D[c] += x.dmg[sp][i]
                if c == ">40": far.append(i)
            for a, b in lib.spans(far, 10):
                m = sum(1 for i in far if a <= i <= b)
                if m >= 8: W.append((N[id(x)], sp, a, b, m))
        t = sum(n.values()); print("  ", k, "|", " | ".join(f"{c}: {n[c] / len(ss):.0f} s {100 * n[c] / t:.0f}% {D[c] / max(1, n[c]) / 1e3:.0f} k/s" for c in ("<15", "15-40", ">40", "?")))
print("\nstretches of 8 s or more over 40 yd:"); 
for w in sorted(W): print(*w)
