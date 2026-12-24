"""compare.py A=DB[,DB..] B=DB[,DB..] [--until S]: the tombs before a Pulverize, the hits and the walk out, side by side; the chance is that of a
difference as large when the keys are dealt to the two sides at random (20000 deals; a ratio pools its parts over the keys)."""
import sys, random, json, sqlite3, statistics as st, collections
from tombs import tombs
a = sys.argv[1:]; until = 420
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
SIDE = {}
for x in a:
    n, f = x.split("=", 1); SIDE[n] = []
    for db in f.split(","):
        K, T = tombs(db, until)
        q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
        for k in K:
            i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (k["key"],)).fetchone()
            k["T"] = [r for r in T if r["key"] == k["key"]]
            k["orders"] = q.execute("select count(distinct json_extract(payload,'$.order_id')) from event_row where run_id=? and instance_id=? and t<? and type='order' and payload like '%\"target_entry\":246591%' and payload like '%accepted%'", (R, i, s + until * 1000)).fetchone()[0]
            SIDE[n].append(k)
I = lambda k, f=lambda r: True: [r for r in k["T"] if r["land"] and r["inside"] and f(r)]
O = lambda k: [r for r in k["T"] if not (r["land"] and r["inside"]) and r["end"] and not r["died"]]
dps = lambda r: r["role"] != "tank"
cap = lambda r: r["end"] if r["end"] else 15.0
RATIO = {
    "tombs with a strike to come, freed with time to walk out": lambda k: (sum(r["spare"] >= 0 for r in I(k)), len(I(k))),
    "  of these not the tank's": lambda k: (sum(r["spare"] >= 0 for r in I(k, dps)), len(I(k, dps))),
    "  of these the tank's": lambda k: (sum(r["spare"] >= 0 for r in I(k, lambda r: not dps(r))), len(I(k, lambda r: not dps(r)))),
    "  freed before the cast begins (4 s before the hit)": lambda k: (sum(r["land"] - cap(r) >= 4 for r in I(k)), len(I(k))),
    "mean s a tomb stands, strike to come (15 at most)": lambda k: (sum(min(cap(r), 15) for r in I(k)), len(I(k))),
    "mean s a tomb stands, no strike (15 at most)": lambda k: (sum(min(r["end"], 15) for r in O(k)), len(O(k))),
    "mean s to spare after the walk out (-5 at least)": lambda k: (sum(max(r["spare"], -5) for r in I(k)), len(I(k))),
    "mean s from the tomb's end to outside, freed in the cast": lambda k: (lambda L: (sum(min(r["out"], 5) for r in L), len(L)))([r for r in I(k) if r["out"] is not None and 0 < r["land"] - cap(r) < 4]),
    "hits a finished Pulverize": lambda k: (k["hits"], k["casts"]),
    "  on members tombed before it": lambda k: (k["hits_tombed"], k["casts"]),
    "  on the tank": lambda k: (k["hits_tank"], k["casts"]),
    "  deadly": lambda k: (k["killed"], k["casts"]),
    "orders to a tomb a tomb": lambda k: (k["orders"], len(k["T"])),
}
(na, A), (nb, B) = SIDE.items()
print(f"{na}: {len(A)} keys, {nb}: {len(B)} keys, to {until} s")
rnd = random.Random(1)
val = lambda P: (sum(p[0] for p in P) / max(sum(p[1] for p in P), 1e-9))
for n, f in RATIO.items():
    x, y = [f(k) for k in A], [f(k) for k in B]; d = abs(val(x) - val(y)); z = x + y; hit = 0
    for _ in range(20000):
        rnd.shuffle(z); hit += abs(val(z[:len(x)]) - val(z[len(x):])) >= d - 1e-9
    sh = lambda P: f"{sum(p[0] for p in P):.4g}/{sum(p[1] for p in P)} = {val(P):.3f}"
    print(f"{n:58s} {na} {sh(x):24s} {nb} {sh(y):24s} chance {hit/20000:.3f}")
