"""spikes.py: what a member other than the tank really loses to a Spirit of Hunger's Feast of Misery and to a Keen-Eyed Striker's Razor Dive (5 s from the first
tick after 6 s without one): gross loss to all sources, its own healing and others' healing in those 5 s, the net fall and the lowest health; the healing of all
members in those 5 s; the best 5 / 10 / 20 / 40 s of healing from others by most creatures alive; and the reach shares by creatures alive."""
import collections, pickle, statistics as st
import ours_need as O
R_T = {241813: 88e3, 241808: 165.6e3, 241816: 78e3, 241814: 49.6e3, 241809: 37.5e3, 245855: 163.5e3}
R_O = {241813: 17.9e3, 241808: 0, 241816: 104e3, 241814: 1.2e3, 241809: 0, 245855: 153.7e3}
FEAST, DIVE = (1238725, 1238687), (1238439, 1238440)
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
tk, hl, role, al = O.reference()
import pack_lib as L
rl = L.ref("26582959").life
G = [dict(taken=tk, heals=hl, role=role, deaths=[], life={k: (a - 20, b - 20, e, d) for k, (a, b, d, e) in rl.items() if b < 235 and a < 219}, o={"fight_s": 199}, key=("ref",))] + F
q = lambda v: " ".join(f"{x / 1e3:5.0f}" for x in st.quantiles(v, n=4)) if len(v) > 1 else "-"
for tag, ids in (("Feast of Misery", FEAST), ("Razor Dive", DIVE)):
    for who in ("ref", "ours"):
        W = collections.defaultdict(list); n = died = 0
        for f in G:
            if (f["key"][0] == "ref") != (who == "ref"): continue
            by = collections.defaultdict(list)
            for t in f["taken"]:
                if f["role"][t[1]] != "t" and t[3] in ids: by[t[1]].append(t)
            starts = []
            for m, l in by.items():
                l.sort(); last = -99
                for t in l:
                    if t[0] - last > 6:
                        a = t[0]; w = [x for x in f["taken"] if x[1] == m and a - .1 <= x[0] < a + 5]; h = [x for x in f["heals"] if x[2] == m and a - .1 <= x[0] < a + 5]
                        g = sum(x[4] for x in w); s = sum(x[4] for x in h if x[1] == m); e = sum(x[4] for x in h if x[1] != m)
                        dead = any(d[0] == m and a - .1 <= d[1] < a + 5.5 for d in f["deaths"]); n += 1; died += dead
                        if not dead: W["gross"].append(g); W["own"].append(s); W["others'"].append(e); W["net"].append(g - s - e); W["max health"].append(w[0][8]); W["lowest %"].append(1e5 * min(x[7] / x[8] for x in w if x[8])if any(x[8] for x in w) else 1e5)
                        W["own share"].append(1e5 * s / max(g, 1)); starts.append(a)
                    last = t[0]
            for a in starts[:1]: W["party healed by others a s"].append(sum(x[4] for x in f["heals"] if x[1] != x[2] and a <= x[0] < a + 5) / 5)
        print(f"{tag} {who}: {n} members hit, {died} died; quartiles k:", "; ".join(f"{k} {q(v)}" for k, v in W.items()))
B = collections.defaultdict(lambda: collections.defaultdict(list)); RS = collections.defaultdict(lambda: [0, 0, 0, 0, 0, 0])
for f in G:
    n = int(f["o"]["fight_s"]) + 1; S = O.series(f["taken"], f["heals"], f["role"], n); a = O.alive(f["life"], n); m = max(a)
    k = "ref" if f["key"][0] == "ref" else "13+" if m >= 13 else "9-12" if m >= 9 else "6-8" if m >= 6 else "3-5" if m >= 3 else "1-2"
    e = [x["ext tank"] + x["ext others"] for x in S]
    for w in (5, 10, 20, 40):
        if len(e) >= w: B[k][w].append(max(sum(e[i:i + w]) / w for i in range(len(e) - w + 1)))
    dead = min([d[1] for d in f["deaths"]] or [1e9])
    for s, x in enumerate(S):
        if s > dead: break
        c = [z for z in f["life"].values() if z[0] - 1 <= s <= z[1] and z[2] in R_T]
        if not c: continue
        r = RS["ref" if f["key"][0] == "ref" else "ours", min(len(c) // 3 * 3, 15)]
        r[0] += x["tank"]; r[1] += sum(R_T[z[2]] for z in c); r[2] += x["others"]; r[3] += sum(R_O[z[2]] for z in c); r[4] += 1; r[5] += x["self tank"] + 1j * x["self others"]
print("best window of healing from others, k a second: quartiles, max")
for k, c in B.items(): print(f"{k:5s}", "; ".join(f"{w} s: {q(v)} max {max(v) / 1e3:.0f} (n {len(v)})" for w, v in c.items()))
print("reach before the first death, by creatures alive: seconds, tank loss / rows, others' loss / rows; own healing / loss, tank and others")
for k, r in sorted(RS.items()): print(k, r[4], f"{r[0] / max(r[1], 1):.2f} {r[2] / max(r[3], 1):.2f}  {r[5].real / max(r[0], 1):.2f} {r[5].imag / max(r[2], 1):.2f}")
