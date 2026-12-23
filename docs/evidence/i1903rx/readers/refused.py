"""refused.py RO_READERS PICKLES: the seconds a fight ran under each answer that kept the next route pull from it (`pull.leftover` refused, until the next leftover row), by keystone and stretch of the route pull number in the answer."""
import sys, collections as C
sys.path.insert(0, sys.argv[1])
import mj
T = C.defaultdict(C.Counter); N = C.Counter()
for P in mj.load(sys.argv[2]):
    rows = [e for e in P["ev"] if e[3] == "leftover"]; N[P["lv"]] += 1; last = 0
    route = [(e[0], e[4].get("route_pull") or 0) for e in P["ev"] if e[3] == "route_pull"]
    for a, b in zip(rows, rows[1:]):
        if a[4].get("result") != "refused": continue
        last = max([n for t, n in route if t <= a[0]], default=0)
        w = a[4]["why"].split(":")[-1]; place = "pulls 1-9" if last < 10 else "10-15" if last < 16 else "16-24" if last < 25 else "25-29" if last < 30 else "30-35"
        for x in w.split(","): T[P["lv"], place][x] += min(b[0] - a[0], 60) / len(w.split(","))
for (lv, place), c in sorted(T.items()): print(f"+{lv} {place}: " + ", ".join(f"{w} {v / N[lv]:.0f}" for w, v in c.most_common(9)))
