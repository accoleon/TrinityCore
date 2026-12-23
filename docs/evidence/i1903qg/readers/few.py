"""few.py S.pkl: seconds of trash combat with five creatures or fewer alive, by the place in the fight: tail (eight or more alive in the 40 s before), draw (eight or more in the 40 s after), small (neither).
Fights: trash seconds joined over gaps up to 5 s. With the damage a second, and how many creatures of each kind were alive last."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S)
print("side | trash s a key | 8+ alive | 6-7 | few: tail, draw, both, small (k/s) | small fights a key, their median length and most alive")
for k, ss in G.items():
    n = C.Counter(); D = C.Counter(); fights = []; ent = C.defaultdict(C.Counter)
    for x in ss:
        T = set(x.trash)
        for sp in lib.spans(x.trash, 5): 
            m = max(len(x.alive[i]) for i in range(sp[0], sp[1] + 1)); fights.append((sp[1] - sp[0] + 1, m))
        for i in x.trash:
            a = len(x.alive[i])
            if a >= 6: c = "8+" if a >= 8 else "6-7"
            else:
                def peak(r):
                    p = 0
                    for j in r:
                        if j not in T and j + 1 not in T and j - 1 not in T: break
                        p = max(p, len(x.alive[j]))
                    return p
                b = peak(range(i, i - 40, -1)); f = peak(range(i, i + 40)); c = "both" if b >= 8 and f >= 8 else "tail" if b >= 8 else "draw" if f >= 8 else "small"
                for g in x.alive[i]: ent[c][x.ent[g]] += 1
            n[c] += 1; D[c] += sum(x.dmg[s][i] for s in lib.SPECS)
    m = len(ss); r = lambda c: f"{n[c] / m:.0f} ({D[c] / max(1, n[c]) / 1e3:.0f})"; sm = [f for f in fights if f[1] < 8]
    print(k, "|", round(sum(n.values()) / m), "|", " | ".join(r(c) for c in ("8+", "6-7", "tail", "draw", "both", "small")), "|", round(len(sm) / m, 1), st.median(f[0] for f in sm), st.median(f[1] for f in sm), "| all fights a key", round(len(fights) / m, 1))
    for c in ("tail", "small"): print("     ", c, "alive, creature-seconds a key:", ", ".join(f"{e} {v / m:.0f}" for e, v in ent[c].most_common(9)))
