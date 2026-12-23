"""spells8.py S.pkl SPEC [LO HI]: the member's seconds within 40 yd of the tank and alive with LO..HI (8..60) creatures alive on trash: per spell k/s, hits a minute, casts a minute, k a plain hit. Spells of one name are one row."""
import sys, collections as C, statistics as st; import lib; from causes_state import near
S = lib.load(sys.argv[1]); sp = sys.argv[2]; LO, HI = (int(sys.argv[3]), int(sys.argv[4])) if len(sys.argv) > 4 else (8, 60); G = lib.groups(S); NM = S["26968381"].s["names"]; R = {}
nm = lambda s: "melee" if s == 0 else NM.get(s) or str(s)
for k, ss in G.items():
    n = 0; d = C.Counter(); h = C.Counter(); c = C.Counter(); pl = C.defaultdict(list); al = 0
    for x in ss:
        ok = near(x, sp); ok = {i for i in ok if LO <= len(x.alive[i]) <= HI}; n += len(ok); al += sum(len(x.alive[i]) for i in ok)
        for t, w, s, v, cr, g, e, kd, pet in x.s["d"]:
            if w == sp and int(t) in ok:
                q = nm(s) + (" (pet)" if pet else ""); d[q] += v; h[q] += 1
                if not cr and not kd and v: pl[q].append(v)
        for t, s in x.s["c"][sp]:
            if int(t) in ok: c[nm(s)] += 1
    R[k] = (n, d, h, c, pl, al / n, len(ss))
ks = list(R); print(sp, LO, HI, "| " + " | ".join(f"{k}: {R[k][0] / R[k][6]:.0f} s, alive {R[k][5]:.1f}, {sum(R[k][1].values()) / R[k][0] / 1e3:.0f} k/s" for k in ks)); print("spell | per side: k/s, hits a min, casts a min, k a plain hit")
al = C.Counter()
for k in ks:
    for q, v in R[k][1].items(): al[q] = max(al[q], v / R[k][0])
for q in set().union(*(R[k][3] for k in ks)): al.setdefault(q, 0) if max(60 * R[k][3][q] / R[k][0] for k in ks) > .4 else None
for q, v in sorted(al.items(), key=lambda z: -z[1])[:38]: print(f"{q[:28]:28} | " + " | ".join(f"{R[k][1][q] / R[k][0] / 1e3:5.0f} {60 * R[k][2][q] / R[k][0]:4.0f} {60 * R[k][3][q] / R[k][0]:4.1f} {st.median(R[k][4][q]) / 1e3 if R[k][4][q] else 0:4.0f}" for k in ks))
