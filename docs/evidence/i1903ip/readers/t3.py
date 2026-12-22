"""t3.py WORKDIR: damage dealt by member and ability, the first Spirit's share, targets a cast, its health and the pack's over time, enemies' casts."""
import sys
from common import *
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
AB = R["abil"]
from names import N as DB2
nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
end = lambda P: min([1e9] + P.get("wipe", []) + [t for t, *_ in P.get("deaths", []) if t > 20])
def agg(P, lo, hi, sel, key):
    c = C.Counter()
    for x in P["done"]:
        if lo <= x[0] < hi and sel(x): c[key(x)] += x[3]
    return c
for lo, hi in ((-10, 20), (20, 60)):
    print(f"\ndamage by member and ability, {lo} to {hi} s: all M (on the first Spirit M) [hits], reference / ours mean of the parties")
    for m in ORDER:
        sel = lambda x: x[1] == m; sp = lambda x: x[1] == m and x[4] == SPIRIT; k = lambda x: nm(x[2])
        ps = [P for P in O.values() if end(P) >= hi or hi <= 20]
        n = len(ps); a = agg(R, lo, hi, sel, k); b = sum((agg(P, lo, hi, sel, k) for P in ps), C.Counter()); sa = agg(R, lo, hi, sp, k); sb = sum((agg(P, lo, hi, sp, k) for P in ps), C.Counter())
        h = lambda P: C.Counter(k(x) for x in P["done"] if lo <= x[0] < hi and sel(x)); ha = h(R); hb = sum((h(P) for P in ps), C.Counter())
        print(f" {m}: {sum(a.values())/1e6:.1f} ({sum(sa.values())/1e6:.1f}) / {sum(b.values())/n/1e6:.1f} ({sum(sb.values())/n/1e6:.1f})")
        for s in sorted(set(a) | set(b), key=lambda s: -max(a[s], b[s] / n))[:14]: print(f"   {s:28} {a[s]/1e6:6.2f} ({sa[s]/1e6:5.2f}) [{ha[s]:3}] / {b[s]/n/1e6:6.2f} ({sb[s]/n/1e6:5.2f}) [{hb[s]/n:5.1f}]")
print("\nenemy abilities begun or cast, second from the stand")
for name, P in [("ref", R)] + list(O.items()):
    e = 90
    row = C.defaultdict(list)
    for t, y, ent, key, sp, d in P["enemy"]:
        if y == "enemy_cast" and -10 <= t < min(e, end(P) + 3 if name != "ref" else 84) and ent in (SPIRIT, EFFIGY, STRIKER, GATHERER, TENDER, MATRIARCH): row[f"{ent} {nm(sp)} {sp}"].append(round(t))
    print(name); [print("   ", k, len(v), v if len(v) < 30 else "") for k, v in sorted(row.items())]
