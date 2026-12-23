"""crit.py S.pkl: Elemental crit share by creature entry and by seconds since the last Elemental Blast 117014, Earthquake and Chain Lightning on trash."""
import sys, bisect, collections as C; import lib
S = lib.load(sys.argv[1])
for g, ss in lib.groups(S).items():
    T = C.defaultdict(lambda: [0, 0])
    for x in ss:
        tr = set(x.trash); cs = {n: sorted(t for t, s in x.s["c"]["Elemental"] if s in ids) for n, ids in dict(blast=(117014,), asc=(114050, 1219480), storm=(191634,), swift=(443454,), lust=(32182,)).items()}
        for h in x.s["d"]:
            if h[1] == "Elemental" and h[2] in (77478, 447425, 188443, 45297, 298765) and int(h[0]) in tr:
                n = {77478: "EQ", 447425: "CL", 188443: "CL", 45297: "CL", 298765: "EQo"}[h[2]]
                for q in [(n, "all")] + [(n, f"{c}{'<' + str(w) if y else ' not'}") for c, w in (("blast", 10), ("asc", 18), ("lust", 40)) for i in [bisect.bisect_right(cs[c], h[0])] for y in [i > 0 and h[0] - cs[c][i - 1] < w]]:
                    T[q][0] += h[4]; T[q][1] += 1
    print(f"{g:8}", "; ".join(f"{a} {b} {100 * v[0] / v[1]:.0f}% of {v[1]}" for (a, b), v in sorted(T.items())))
