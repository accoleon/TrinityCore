"""stacked.py: how the pack closes on the tank after the stand: share of the living creatures within 8 yd of the tank by second, references (creature positions of the log) and ours
(`stand_pack` rows); the share at the first major; which creatures hold the 70% rule back; by the creatures' own cluster (most creatures within 8 yd of one of them)."""
import math, sqlite3
from latency import *
from collections import Counter


def refpack(q):
    r = mpc.resolve_ref(q.key, mpc.WclCache(L.RT / "cache" / "warcraftlogs")); tk = r.by_role("tank")[0]; life = L.ref(q.key).life; out = {}
    for t in [x / 2 for x in range(-6, 31)]:
        a = r.near(f"{tk}.0", q.S + t, 1.5)
        c = [r.near(k, q.S + t, 2.5) for k, v in life.items() if v[0] - 3 <= q.S + t <= v[1] and v[2] > 1e6]
        c = [x for x in c if x]
        if a and len(c) >= 3: out[t] = ([math.dist(a[1:3], x[1:3]) for x in c], max(sum(math.dist(y[1:3], x[1:3]) <= 8 for x in c) for y in c))
    return out


def ourpack(q):
    path, run, start, group = q.db; con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True); t0 = start + int(q.S * 1000); out = {}
    for t, p in con.execute("select t,payload from event where run_id=? and feature='pull' and type='stand_pack' and t between ? and ? and json_extract(payload,'$.group')=? order by t", (run, t0 - 3000, t0 + 15000, group)):
        d = json.loads(p); u = [x.split(":") for x in d["units"].split(";") if x]; c = [(float(x[1]), float(x[2]), x[0], x[4]) for x in u]
        if len(c) >= 3: out[round((t - t0) / 500) / 2] = ([math.dist((d["tank_x"], d["tank_y"]), x[:2]) for x in c], max(sum(math.dist(y[:2], x[:2]) <= 8 for x in c) for y in c), c, d)
    return out


if __name__ == "__main__":
    T = (-2, 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12)
    print("mean share within 8 yd of the tank | mean largest cluster share, by s from the stand " + " ".join(f"{t:>9d}" for t in T))
    S = {}
    for name, qs, f in (("+24 +25 +23 +22 +21, 8+ creatures", [q for q in G["refs"] if q.pack >= 8], refpack), ("ours 5-7", [q for q in G["ours"] if max(q.n[k] for k in range(15)) <= 7], ourpack), ("ours 8+", [q for q in G["ours"] if max(q.n[k] for k in range(15)) > 7], ourpack)):
        P = [(q, f(q)) for q in qs]; S[name] = P; o = []
        for t in T:
            v = [p[t] for q, p in P if t in p]; o.append(f"{st.mean(sum(d <= 8 for d in x[0]) / len(x[0]) for x in v):.2f}|{st.mean(x[1] / len(x[0]) for x in v):.2f}" if v else "-")
        print(f"{name:36s} n {len(P):3d}" + " " * 37 + " ".join(f"{x:>9s}" for x in o))
    print("\nat the first Avatar / Incarnation / Adrenaline Rush: s, share within 8 yd of the tank, largest cluster share (references each; ours median)")
    for name, P in S.items():
        for sp in DPS:
            v = []
            for q, p in P:
                m = next((t for t, x in q.casts.get(sp, ()) if -3 <= t < 15 and x in M1[sp]), None)
                k = m is not None and min(p, key=lambda x: abs(x - m), default=None)
                if m is not None and k is not None and k is not False and abs(k - m) < 1.1: v.append((m, sum(d <= 8 for d in p[k][0]) / len(p[k][0]), p[k][1] / len(p[k][0]), len(p[k][0])))
            if v: print(f"  {name[:22]:24s}{sp:14s} n {len(v)}  " + (" ".join("%.1f:%.2f/%.2f of %d" % x for x in v) if len(v) < 8 else "%.1f s %.2f / %.2f of %d" % tuple(med([x[i] for x in v]) for i in range(4))))
    print("\nours: the first second the largest cluster holds 70% against the first with 70% within 8 yd of the tank; the creatures out of the 8 yd in between, by entry and kind")
    for name in ("ours 5-7", "ours 8+"):
        a, b, far, d2 = [], [], Counter(), []
        for q, p in S[name]:
            x = next((t for t in sorted(p) if t >= 0 and p[t][1] >= .7 * len(p[t][0])), None); y = next((t for t in sorted(p) if t >= 0 and sum(d <= 8 for d in p[t][0]) >= .7 * len(p[t][0])), None)
            if x is not None: a.append(x)
            if y is not None: b.append(y)
            for t in sorted(p):
                if x is not None and x <= t < (y if y is not None else 15):
                    d2.append(sorted(p[t][0])[len(p[t][0]) // 2])
                    for d, c in zip(p[t][0], p[t][2]):
                        if d > 8: far[c[2], c[3]] += 1
        print(f"  {name}: cluster {qu(a)} n {len(a)} | tank {qu(b)} n {len(b)} of {len(S[name])}; median creature then {med(d2):.0f} yd from the tank; {far.most_common(8)}")
    ex = [(q, p) for q, p in S["ours 5-7"]][:3]
    for q, p in ex:
        print("\n", q.label, "tank and the creatures' yards by second");
        for t in sorted(p):
            if t % 1 == 0: d = p[t][3]; print(f"   {t:5.1f} tank ({d['tank_x']:.0f},{d['tank_y']:.0f}) step {d['step']} anchor {d['anchor']} gate {d['gate']}: " + " ".join(f"{c[2]}{c[3]}:{y:.0f}" for y, c in sorted(zip(p[t][0], p[t][2]))))
