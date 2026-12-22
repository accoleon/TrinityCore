"""worst5.py: the worst 5 s of any member other than the tank in a fight, gross loss and net fall (loss less all healing), against the spike of the largest entry
alive and the mean loss to the other entries, by creatures most alive and with or without a Spirit of Hunger."""
import collections, pickle, statistics as st
import ours_need as O, pack_lib as L
from projlib import ROWS, HP
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
tk, hl, role, al = O.reference()
G = [dict(taken=tk, heals=hl, role=role, deaths=[], life={k: (a - 20, b - 20, e, d) for k, (a, b, d, e) in L.ref("26582959").life.items() if a < 219}, o={"fight_s": 199}, key=("ref",))] + F
R = collections.defaultdict(list)
for f in G:
    ent = [z for z in f["life"].values() if z[2] in HP and z[3] > 5e5]
    if not ent or f["o"]["fight_s"] < 10: continue
    n = max(O.alive(f["life"], int(f["o"]["fight_s"]) + 1)); E = {z[2] for z in ent}; top = max(E, key=lambda e: ROWS[e][2]); dead = {d[0] for d in f["deaths"]}
    end = min([d[1] for d in f["deaths"]] or [1e9]); g = nt = 0; died = bool(dead); times = collections.Counter()
    for m in f["role"]:
        if f["role"][m] == "t": continue
        ev = sorted([(t[0], t[4]) for t in f["taken"] if t[1] == m and t[4] and t[0] <= end + .01] + [(h[0], -h[4]) for h in f["heals"] if h[2] == m and h[4] and h[0] <= end])
        for i, (a, v) in enumerate(ev):
            if v <= 0: continue
            s = q = 0
            for t, w in ev[i:]:
                if t >= a + 5: break
                s += w; q += max(w, 0); nt = max(nt, s)
            g = max(g, q)
    mid = sorted(ent, key=lambda z: z[0]); secs = max(1, max(z[1] for z in ent)); rest = sum(ROWS[z[2]][1] * (z[1] - z[0]) for z in ent if z[2] != top) / secs / 4
    R["ref" if f["key"][0] == "ref" else "ours", "Spirit" if 245855 in E else "none", "9+" if n >= 9 else "6-8" if n >= 6 else "3-5" if n >= 3 else "1-2"].append((g, nt, ROWS[top][2], rest * 5, died))
print("who, with a Spirit, most alive: fights (with a death); gross 50/75/90%, net 50/75/90%, spike row, 5 s of the rest (k)")
d = lambda v, i, p: sorted(x[i] for x in v)[int(p * (len(v) - 1))] / 1e3
for k, v in sorted(R.items()): print(*k, len(v), f"({sum(x[4] for x in v)})", *(f"{d(v, 0, p):.0f}" for p in (.5, .75, .9)), "|", *(f"{d(v, 1, p):.0f}" for p in (.5, .75, .9)), "|", f"{st.mean(x[2] for x in v) / 1e3:.0f} {st.mean(x[3] for x in v) / 1e3:.0f}")
