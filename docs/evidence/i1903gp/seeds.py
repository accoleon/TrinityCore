"""seeds.py: per entry at +24 from the tuning half (prints both): the worst drop one creature made in one fight before the first death, as quantiles, and the part each further creature of the entry
adds to the worst drop all of them make on one member (least squares over the creatures standing); +20 fights scaled to +24. table(half): {entry: sorted drops}, stack {entry: part}."""
from common import *
def joint(f, end):
    """{entry: {creatures standing: worst drop of the entry on one member}}"""
    out = collections.defaultdict(dict); by = collections.defaultdict(list)
    for t in f["taken"]:
        if t[1] != f["tank"] and t[0] <= end: by[t[1]].append((t[0], 0, t))
    for h in f["heals"]:
        if h[2] != f["tank"]: by[h[2]].append((h[0], 1, h))
    for m, ev in by.items():
        ev.sort(key=lambda e: e[:2]); last = {}
        for i, (s0, k, r) in enumerate(ev):
            if k or r[3] not in NAME or r[5] + r[6] <= 0 or s0 - last.get(r[3], -9) < 1: continue
            e = r[3]; last[e] = s0; own = heal = d = 0.0
            for s, k, x in ev[i:]:
                if s - s0 >= W: break
                if k: heal += x[3]
                elif x[3] == e: own += x[5]; d = max(d, own - heal)
            n = max(1, sum(l[0] - .5 <= s0 <= l[1] + .5 for l in f["life"].values() if l[2] == e)); out[e][n] = max(out[e].get(n, 0), d)
    return out
def table(F, half=None):
    Dr = collections.defaultdict(list); a = collections.Counter(); b = collections.Counter(); J = []
    for f in F:
        if f["level"] < 20 or half is not None and f["half"] != half: continue
        k = mult(24) / mult(f["level"]); end = f["deaths"][0][0] + .01 if f["deaths"] else 1e9; worst = {}; 
        for (u, m), v in drops(f, end).items():
            for x in v: worst[u] = max(worst.get(u, 0), x[2])
        ent = {}
        for u, l in f["life"].items():
            if l[2] in NAME and l[1] - l[0] >= 3 and l[0] < end: ent[l[2]] = max(ent.get(l[2], 0), worst.get(u, 0))
        for e, d in ent.items(): Dr[e].append(d * k)
        for e, x in joint(f, end).items():
            for n, s in x.items(): J.append((e, n, s * k))
    mean = {e: st.mean(v) for e, v in Dr.items()}
    for e, n, s in J:
        if n > 1 and mean.get(e): a[e] += (s / mean[e] - 1) * (n - 1); b[e] += (n - 1) ** 2
    return {e: sorted(v) for e, v in Dr.items()}, {e: a[e] / b[e] for e in b}, J, mean
if __name__ == "__main__":
    F = ALL()
    for h, nm in ((0, "tuning half"), (1, "judging half"), (None, "all")):
        d, s, J, mean = table(F, h); print(nm)
        for e in NAME:
            if e not in d: continue
            nb = collections.defaultdict(list); [nb[n].append(x / max(mean[e], 1)) for E, n, x in J if E == e]
            print(f"   {NAME[e]:13s} fights {len(d[e]):3d} k mean {mean[e]/1e3:4.0f} 50/60/70/75/80/90% " + "/".join("%.0f" % (x / 1e3) for x in q(d[e], .5, .6, .7, .75, .8, .9)) + f" | each further adds {s.get(e, 0):+.2f}; worst joint over the mean by standing " + " ".join(f"{n}:{st.mean(v):.2f}/{len(v)}" for n, v in sorted(nb.items())))
