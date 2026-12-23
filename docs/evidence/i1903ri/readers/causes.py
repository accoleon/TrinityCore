"""causes.py S.pkl PKLDIR_PO PKLDIR_NO: damage a member loses a key on trash, by cause. Every second of trash combat of a member is one of: dead; far (over 40 yd from the tank; by what moves it: boon or gate errand, run back, draw, other);
idle (no cast finished or begun by its next one within 2.5 s, no blow by its own hand within 1.5 s); active. Lost = seconds x the member's active rate at that number of creatures alive less what it did deal.
Rate: active seconds x (the two logs' active rate at that number less ours); the logs' rate is the mean of both. Mix is left out: it is the packs."""
import sys, math, bisect, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); N = {id(v): k for k, v in S.items()}; D = {"po": sys.argv[2], "no": sys.argv[3]} if len(sys.argv) > 3 else {}
BIN = [(0, 1), (2, 3), (4, 5), (6, 7), (8, 10), (11, 14), (15, 60)]; b_of = lambda a: next(j for j, (p, q) in enumerate(BIN) if p <= a <= q)
def at(p, t):
    j = bisect.bisect_left(p, (t,)); c = [q for q in p[max(0, j - 1):j + 1] if abs(q[0] - t) <= 6]
    return c[0][1:] if c else None
WHY = (("boon", ("dungeon_boon_use",)), ("gate", ("dungeon_gate_use",)), ("run back", ("dungeon_run_back",)))
def state(x):
    k = N[id(x)]; why = {}
    if k[:2] in D:
        P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb"))
        for e in P["ev"]:
            c = e[4].get("caller")
            for w, cs in WHY:
                if c in cs and e[1] in P["mem"]: why.setdefault((P["mem"][e[1]], w), []).append(e[0])
    out = {}
    tk = sorted(x.s["pos"]["Blood"])
    for sp in lib.SPECS:
        ps = sorted(x.s["pos"][sp]); ct = sorted(t for t, _ in x.s["c"][sp]); own = sorted(d[0] for d in x.s["d"] if d[1] == sp and not d[8]); r = {}
        for i in x.trash:
            if any(s == sp and u <= i < v for s, u, v in x.s["dead"]): r[i] = "dead"; continue
            p, q = at(ps, i), at(tk, i); far = p and q and math.dist(p, q) > 40
            if far and sp != "Blood":
                w = next((w for w, _ in WHY if (sp, w) in why and (lambda v: any(0 <= abs(v[z] - i) <= 8 for z in (bisect.bisect_left(v, i) - 1, min(len(v) - 1, bisect.bisect_left(v, i))) if z >= 0))(why[sp, w])), None)
                if not w: w = "draw" if max((len(x.alive[j]) for j in range(i, i + 25)), default=0) > len(x.alive[i]) else "other"
                r[i] = "far " + w; continue
            j = bisect.bisect_right(ct, i + .5); near = (j < len(ct) and ct[j] - i <= 2.5) or (j and i - ct[j - 1] <= 1.5); z = bisect.bisect_left(own, i - 1.5); blow = z < len(own) and own[z] <= i + 1.5
            r[i] = "active" if near or blow else "idle"
        out[sp] = r
    return out
T = {k: [(x, state(x)) for x in ss] for k, ss in G.items()}
def rates(L):
    n = C.Counter(); d = C.Counter()
    for x, z in L:
        for sp in lib.SPECS:
            for i, w in z[sp].items():
                if w == "active": b = b_of(len(x.alive[i])); n[sp, b] += 1; d[sp, b] += x.dmg[sp][i]
    return {q: d[q] / n[q] for q in n}, n
logs = [rates(T["log +24"]), rates(T["log +21"])]
ref = {q: st.mean(r[q] for r, n in logs if q in r and n[q] >= 10) for q in set(logs[0][0]) | set(logs[1][0]) if any(q in r and n[q] >= 10 for r, n in logs)}
print("million damage a key lost (seconds a key)"); tot = {}
for k, L in T.items():
    own, _ = rates(L); m = len(L); print(f"\n{k}: party trash damage a key {sum(x.dmg[s][i] for x, _ in L for s in lib.SPECS for i in x.trash) / m / 1e6:.0f} M in {sum(len(x.trash) for x, _ in L) / m:.0f} s"); P = C.Counter()
    for sp in lib.SPECS:
        l = C.Counter(); n = C.Counter()
        for x, z in L:
            for i, w in z[sp].items():
                b = b_of(len(x.alive[i])); n[w] += 1
                if w == "active":
                    if (sp, b) in ref: v = ref[sp, b] - x.dmg[sp][i]; l["rate 8+" if b >= 4 else "rate <8"] += v; n["rate 8+" if b >= 4 else "rate <8"] += 1
                elif (sp, b) in own: l[w] += own[sp, b] - x.dmg[sp][i]
        print(f"  {sp:9}", " | ".join(f"{w} {l[w] / m / 1e6:.0f} ({n[w] / m:.0f})" for w, _ in sorted(l.items(), key=lambda q: -q[1])))
        P.update({w: v / m / 1e6 for w, v in l.items()})
    print("  party    ", " | ".join(f"{w} {v:.0f}" for w, v in P.most_common()))
