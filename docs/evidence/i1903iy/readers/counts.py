"""counts.py DB RUN: per Sentinel of Winter pull, tornado touches, Shroud hits, Rime Detonations (S = the circle ended during a Frozen Tempest), hits outside the eye,
and the per-cycle totals of the run by key level (t and k parties +24, others +20)."""
import sys
from ours import load
CYCLE = 63.1
tot = {}
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter"):
    hit = lambda s: [e[0] for e in p["ev"] if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") == s]
    det = sorted({round(t) for t in hit(1263597)})
    storm = lambda t: 50.6 <= (t % CYCLE) <= 63.0 or (t % CYCLE) < 0.4
    row = [len(hit(1235641)), len(hit(1235829)), len(det), len(hit(1297749))]
    k = "+24" if p["tag"][0] in "tk" else "+20"
    a = tot.setdefault(k, [0, 0, 0, 0, 0.0, 0, 0]); a[:4] = [x + y for x, y in zip(a, row)]; a[4] += p["len"]; a[5] += 1; a[6] += p["result"] == "kill"
    print(f"{p['tag']} {k} {p['result']} {p['len']:.0f} s: touches {row[0]}, Shroud hits {row[1]}, detonations {[str(t) + ('S' if storm(t) else '') for t in det]}, outside hits {row[3]}")
for k, a in sorted(tot.items()): print(f"{k}: {a[6]} kills in {a[5]} pulls, {a[4]:.0f} s: touches {a[0]}, Shroud hits {a[1]}, detonations {a[2]}, outside hits {a[3]}")
