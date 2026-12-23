"""under.py S.pkl PKLDIR_PO PKLDIR_NO: circle casts (Black Powder, Shuriken Storm, Bladestorm, Secret Technique) that struck under half of five or more alive on trash: stretches of them, with the member's and the tank's distance to
the middle of the pack (the tank's `stand_pack` row nearest in time) and the member's commonest rows in the stretch."""
import sys, math, bisect, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); NM = S["26968381"].s["names"]; D = {"po": sys.argv[2], "no": sys.argv[3]}; tot = C.Counter(); lost = C.Counter()
for k in sorted(S):
    if k[:2] not in D: continue
    x = S[k]; P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); gid = {n: g for g, n in P["mem"].items()}
    sp_rows = [(e[0], e[4]) for e in P["ev"] if (e[2], e[3]) == ("pull", "stand_pack")]; st_t = [t for t, _ in sp_rows]
    for sp in ("Subtlety", "Arms"):
        casts = []
        for nm, gap in (("Black Powder", .3), ("Shuriken Storm", .3), ("Bladestorm", .3), ("Secret Technique", 1.)):
            h = sorted((d[0], d[5]) for d in x.s["d"] if d[1] == sp and not d[8] and NM.get(d[2]) == nm); i = 0
            for a, b in lib.spans([q[0] for q in h], gap):
                g = set()
                while i < len(h) and h[i][0] <= b: g.add(h[i][1]); i += 1
                al = x.alive[int(a)]
                if len(al) >= 5 and not x.inboss[int(a)]:
                    tot[k, sp] += len(al); casts.append((a, len(g & al), len(al), nm))
        low = [c for c in casts if c[1] < .5 * c[2]]; pos = sorted(x.s["pos"][sp]); tk = sorted(x.s["pos"]["Blood"])
        for a, b in lib.spans([c[0] for c in low], 6):
            q = [c for c in low if a <= c[0] <= b]; m = sum(c[2] - c[1] for c in q); lost[k, sp] += m; r = C.Counter()
            for e in P["ev"]:
                if a - 2 <= e[0] <= b and e[1] == gid[sp] and e[2] in ("spacing", "target", "encounter", "avoid", "shelter", "owner", "controller", "facing", "steer", "follow", "pull"):
                    p = e[4]; r[f"{e[2]}.{e[3]}:" + "/".join(str(p[z])[:40] for z in ("what", "why", "caller", "result", "kind", "reason", "target") if p.get(z))] += 1
            j = bisect.bisect_left(st_t, a); row = sp_rows[min(j, len(sp_rows) - 1)] if sp_rows else None; info = ""
            if row and abs(row[0] - a) < 2:
                p = row[1]; U = [u.split(":") for u in p["units"].split(";") if u]; me = min(pos, key=lambda v: abs(v[0] - a)); n8 = lambda X, Y: sum(math.hypot(float(u[1]) - X, float(u[2]) - Y) <= 10 for u in U)
                info = f"stand {p['s']:.0f} s{'' if p['stand'] else ' (walk)'} of {len(U)}: within 10 yd of the tank {n8(p['tank_x'], p['tank_y'])}, of the member {n8(me[1], me[2])}, apart {math.hypot(me[1] - p['tank_x'], me[2] - p['tank_y']):.0f}"
            print(f"{k} {sp} {a:.0f}-{b:.0f} casts {len(q)} missed {m} ({', '.join(f'{c[3][:4]} {c[1]}/{c[2]}' for c in q[:4])}) | {info} | " + "; ".join(f"{n} {v}" for n, v in r.most_common(6)))
print({k: f"{100 * lost[k] / tot[k]:.1f}%" for k in sorted(tot)})
