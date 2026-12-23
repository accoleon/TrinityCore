"""pacecast.py S.pkl PKLDIR_PO PKLDIR_NO SPEC: launches on the global cooldown with five or more alive on trash: a minute, the median and p25 time from one to the next by spell (gaps to 2.2 s), and the share of the time in gaps over 2.2 s."""
import sys, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; sp = sys.argv[4]; NM = S["26968381"].s["names"]
OFFG = {57994, 443454, 108271, 114050, 1219480, 191634, 32182, 2825, 1766, 6552, 386164, 386208, 23920, 107574, 118038, 97462, 185313, 121471, 1966, 57934, 20594, 58984, 79206, 31224, 2983, 1236616, 1236994, 58875, 2645, 1261781, 202168, 100, 6544, 36554}
for g, ss in lib.groups(S).items():
    n = sec = 0; G = C.defaultdict(list); long = 0
    for x in ss:
        k = next(q for q in S if S[q] is x)
        if k[:2] in D:
            P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); me = next(q for q, v in P["mem"].items() if v == sp)
            L = sorted((e[0] - (e[4].get("read_ms") or 0) / 1000, int(e[4]["spell"])) for e in P["ev"] if e[1] == me and e[2] == "rotation" and e[3] in ("cast_verified", "cast_unverified") and e[4].get("spell"))
        else: L = list(x.s["c"][sp])
        M = []
        for t, s in L:
            if s in OFFG or (M and t - M[-1][0] < .25): continue
            M.append((t, s))
        ok = {i for i in x.trash if len(x.alive[i]) >= 5}; sec += len(ok); n += sum(int(t) in ok for t, _ in M)
        for (a, s), (b, _) in zip(M, M[1:]):
            if int(a) in ok:
                if b - a <= 2.2: G[s].append(b - a)
                else: long += min(b, a + 60) - a - 1.2
    print(f"{sp} {g:8} {60 * n / sec:.1f} a min in {sec} s, gaps over 2.2 s: {100 * long / sec:.0f}% of the time | median (p25) to the next: " + ", ".join(f"{NM.get(s, s)}[{s}] {st.median(v):.2f} ({sorted(v)[len(v) // 4]:.2f}) x{len(v)}" for s, v in sorted(G.items(), key=lambda q: -len(q[1]))[:7]))
