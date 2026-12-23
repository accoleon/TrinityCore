"""gaps.py S.pkl: gaps between casts over 2.5 s that touch a second with eight or more alive: seconds a key of such time by length and by the cast before the gap, logs and ours; blows of the member inside the gap."""
import sys, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); NM = S["26968381"].s["names"]
for sp in ("Arms", "Elemental", "Subtlety", "Holy", "Blood"):
    print(f"\n{sp}")
    for k, ss in G.items():
        L = C.Counter(); B = C.Counter(); n = 0; tot = 0; hit = 0
        for x in ss:
            big = {i for i in x.trash if len(x.alive[i]) >= 8}; n += len(big); c = sorted(x.s["c"][sp])
            for (a, s1), (b, s2) in zip(c, c[1:]):
                if b - a <= 2.5: continue
                q = sum(1 for i in range(int(a) + 1, int(b)) if i in big) 
                if not q: continue
                tot += q; L["2.5-4" if b - a < 4 else "4-7" if b - a < 7 else "7-15" if b - a < 15 else "15+"] += q; B[s1] += q; hit += sum(1 for i in range(int(a) + 1, int(b)) if i in big and x.dmg[sp][i])
        print(f"  {k}: {100 * tot / n:.0f}% of {n / len(ss):.0f} s; struck in {100 * hit / max(1, tot):.0f}% |", {l: round(100 * v / n, 1) for l, v in sorted(L.items())}, "| after:", ", ".join(f"{NM.get(s) or s} {s} {100 * v / n:.1f}" for s, v in B.most_common(7)))
