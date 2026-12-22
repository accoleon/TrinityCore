"""reference.py: the +24 reference's party and its two gathers (route pulls 1-9; then 10-12 joining at 115 s) through the server's projection. It lived with both."""
import collections
import ours_need as O, pack_lib as L
from projlib import *
tk, hl, role, al = O.reference(); S = O.series(tk, hl, role, 199)
life = {k: v for k, v in L.ref("26582959").life.items() if v[3] in HP and v[2] > 5e5 and v[0] < 200}
mx = collections.defaultdict(list); per = collections.Counter(); own = collections.Counter(); base = collections.Counter(); raw = [0, 0]
for t in tk: mx[t[1]].append(t[8]); per[t[1]] += t[4]
mx = {m: sorted(x for x in v if x)[len([x for x in v if x]) // 2] for m, v in mx.items()}
for a, b, d, e in life.values():
    raw[0] += ROWS[e][0] * (min(b, 219) - a); raw[1] += ROWS[e][1] * (min(b, 219) - a)
for h in hl:
    if h[1] == h[2]: own[h[1]] += h[4] + h[5]
import refcurve as RC
D1 = RC.D1 * (1 + RC.GAIN * .34); ds = collections.Counter()
for rows in L.ref("26582959").dmg.values():
    for x in rows: ds[int(x[0])] += x[2]
dm = sum(ds[s] for s in range(20, 219)) / 199
T = lambda m: role[m] == "t"
loss = [sum(v for m, v in per.items() if T(m)), sum(v for m, v in per.items() if not T(m))]
rt, ro = loss[0] / raw[0], loss[1] / raw[1]
ot = sum(own[m] for m in mx if T(m)) / 199 / (.095 * dm); oo = sum(own[m] for m in mx if not T(m)) / 199 / (.135 * D1 * (dm / D1) ** .75)
eff = [sum(h[4] for h in hl if h[1] == h[2] and T(h[1]) == x) for x in (True, False)]
print(f"reach tank {rt:.2f} others {ro:.2f}; own healing over the server's curve: tank {ot:.2f} others {oo:.2f} (share of the loss {eff[0] / loss[0]:.2f}, {eff[1] / loss[1]:.2f}); max health", {role[m] + str(m): round(v / 1e3) for m, v in mx.items()})
def bodies(ver): return [(T(m), mx[m], mx[m], rt if T(m) else ro * per[m] / loss[1], (eff[0] / loss[0] if T(m) else eff[1] / loss[1]) if ver == "old" else ot if T(m) else oo) for m in mx]
f1 = sorted(v for v in life.values() if v[0] < 100); f2 = sorted(life.values())
if __name__ == "__main__":
    print("first stand", len(f1), "creatures, first hits", [round(v[0]) for v in f1]); print("both", len(f2), "creatures")
    for tag, l in (("route pulls 1-9", f1), ("and 10-12 joining", f2)):
        t0 = l[0][0]; tg = [(v[2], v[3], v[0] - t0) for v in l]
        for ver in ("old", "new", "m1.25", "m1.0"):
            b = bodies(ver); out = []
            for h in (153, 204, 245, 308, 365):
                r = project(ver, tg, b, 12, D1, RC.A, True, RC.GAIN, 1, h * 1e3)
                out.append(f"{h}k " + (f"lives (end pools {100 * r[3]:.0f}%)" if r[1] is None else ("tank" if b[r[2]][0] else "member") + f" ends at {r[1]:.0f} s"))
            print(f"{tag:18s} {ver:5s} kill {r[0]:.0f} s:", "; ".join(out))
