"""values.py: per spell the server's values against the stored runs, tenth/median/ninetieth. Hits are scaled to +24 by the run's own median when compared across keys."""
from common import *
groups = {"ref +24": [ref("26582959")], "ref +18..+25": [ref(s) for s in REFS], "ours +24": [ours(n) for n in P24], "ref +20": [ref("22537757")], "ours +20": [ours(n) for n in P20]}
for sp in (RS, GROUND, BLEED, BOLT, FEAST):
    print(f"\n{NAME[sp]} {sp}")
    for lab, rs in groups.items():
        raw, first, gap, tank, tot, same, dist, simul, mult, per, taken, vic, cmin, life = [], [], [], 0, 0, 0, 0, [], [], [], [], collections.Counter(), 0, 0
        for r in rs:
            H = [h for h in r.hits if h[2] == sp]; raw += [h[5] / 1e3 for h in H if h[5]]; taken += [h[6] / 1e3 for h in H]; tot += len(H); tank += sum(h[1] == r.tank for h in H)
            by = collections.defaultdict(list)
            for h in H: by[h[3]].append(h)
            for m, v in by.items():
                ts = sorted({round(h[0], 1) for h in v}); ts = [t for i, t in enumerate(ts) if i == 0 or t - ts[i - 1] > (.4 if sp in (RS, BOLT) else 5)]
                if m in r.mobs: first.append(ts[0] - r.mobs[m][0])
                gap += [b - a for a, b in zip(ts, ts[1:])]; mult += [sum(abs(h[0] - t) < .15 for h in v) for t in ts] if sp in (RS, BOLT) else []
                vs = [next(h[1] for h in v if round(h[0], 1) == t) for t in ts]; same += sum(a == b for a, b in zip(vs, vs[1:])); dist += len(vs) - 1; cmin += len(ts)
            life += sum(b - a for m, (a, b, e) in r.mobs.items() if e == CASTER[sp])
            ts = sorted((h[0], h[3], h[1]) for h in H)
            simul += [min([abs(t - u) for u, n, _ in ts if n != m] or [99]) for t, m, _ in ts]
        print(f"  {lab:13s} raw k {q(raw):18s} lost k {q(taken):16s} n {tot:4d} on tank {tank:3d} | first {q(first):16s} gap {q(gap):16s} per creature-min {60 * cmin / max(life, 1):.2f} | same victim again {same}/{dist} | victims a cast {q(mult)} | s to the nearest hit of another creature {q(simul)}")
