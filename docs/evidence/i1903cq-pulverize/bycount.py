"""bycount.py NAME=DB[,DB..][@S] ..: the tomb casts with a Pulverize to come by the number of tombs (@S: the first S seconds of each key): the mean stand, the last one free, the tombs
broken too late, and the damage a second (in tombs' health) members deal to tombs over the first 5 s, by role; the chance against the first side at five tombs, casts dealt at random."""
import sys, json, random, statistics as st, collections, sqlite3
from tombs import tombs
S = {}
for x in sys.argv[1:]:
    n, f = x.split("=", 1); f, _, u = f.partition("@"); S[n] = []
    for db in f.split(","):
        q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]; c = collections.defaultdict(list)
        for r in tombs(db, int(u or 100000))[1]:
            if r["land"]: c[r["key"], round((r["t"] + r["land"]) / 2)].append(r)
        U = {i for i, in q.execute("select id from unit where entry=246591")}
        for (k, _), v in c.items():
            i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (k,)).fetchone(); t0 = s + min(r["t"] for r in v) * 1000
            role = dict(q.execute("select guid,role from keystone_member where keystone_run=?", (k,))); d = collections.Counter()
            for g, u_, am in q.execute("select guid,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?", (R, i, t0, t0 + 5000)):
                if u_ in U: d[role.get(g, "other")] += (am or 0) / 1358926 / 5
            S[n].append((v, d))
stand = lambda C: st.mean(min(r["end"] or 15, 15) for c, _ in C for r in c)
late = lambda C: (lambda T: sum(r["spare"] < 0 for r in T) / max(len(T), 1))([r for c, _ in C for r in c if r["inside"]])
rnd = random.Random(1); base = None
for lo, hi in ((1, 3), (4, 4), (5, 5)):
    for n, C in S.items():
        X = [c for c in C if lo <= len(c[0]) <= hi]
        if not X: continue
        T = [r for c, _ in X for r in c if r["inside"]]
        line = f"{lo}-{hi} tombs {n:8s} casts {len(X):3d} stand {stand(X):.2f} s, last free {st.mean(max(r['end'] or 15 for r in c) for c, _ in X):.2f} s, late {sum(r['spare'] < 0 for r in T)}/{len(T)}, tombs a second " + " ".join(f"{k} {st.mean(d[k] for _, d in X):.3f}" for k in ("dps", "tank", "healer"))
        if lo == 5:
            if base is None: base = X
            else:
                for nm, f in (("stand", stand), ("late", late)):
                    z = base + X; D = abs(f(base) - f(X)); h = 0
                    for _ in range(4000): rnd.shuffle(z); h += abs(f(z[:len(base)]) - f(z[len(base):])) >= D - 1e-9
                    line += f" | chance {nm} {h/4000:.3f}"
        print(line)
