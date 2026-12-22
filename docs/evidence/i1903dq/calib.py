#!/usr/bin/env python3
"""How often a low projection is borne out: Combat.heal.projection rows (the healer's reads) against the member's next 3 s.

Usage: calib.py DB[:RUN,..] ...   Window: key start to the first wipe. One row per member and 1 s (the first in it).
`borne out`: the member's lowest health in the next 3 s is 40 percent or less, or it dies; `died`: it dies in 3 s."""
import bisect, sys
from collections import Counter, defaultdict
import healsplit as H
m = H.m; C = defaultdict(Counter); lab = lambda v, E: next(f"{a}-{b}" for a, b in zip(E, E[1:]) if v <= b)
for a in sys.argv[1:]:
    for p in m.Ours(a).parties(24):
        o = p.db; t1 = min(p.wipes[:1] + [p.last]); g = list(p.members); h = p.by_role("healer")[0]
        hp = defaultdict(list); name = {v["name"]: k for k, v in p.members.items()}
        for t, k, d in o.rows(g, "damage", "taken", p.start, t1 + 5000, p.run): hp[k].append((t, 0 if d.get("killed") else 100 * d["hp"] / d["max_hp"]))
        for t, k, d in o.rows(g, "heal", "done", p.start, t1 + 5000, p.run):
            if name.get(d["target"]): hp[name[d["target"]]].append((t, d["target_hp_pct"]))
        for v in hp.values(): v.sort()
        seen = set()
        for t, _, d in o.rows([h], "heal", "projection", p.start, t1, p.run):
            k = d["member_guid"]
            if (k, t // 1000) in seen or d["now_pct"] <= 0: continue
            seen.add((k, t // 1000)); v = hp[k]; i = bisect.bisect_right(v, (t, 999)); w = [x[1] for x in v[i:bisect.bisect_right(v, (t + 3000, 999))]]
            role = "tank" if p.members[k]["role"] == "tank" else "other"
            c = C[(role, lab(max(0, min(100, d["projected_pct"])), [-1, 0, 20, 35, 50, 60, 80, 100]), lab(min(100, d["now_pct"]), [0, 50, 80, 100]))]
            c["n"] += 1; c["out"] += bool(w and min(w) <= 40); c["died"] += bool(w and min(w) <= 0)
print("| member | projected % | now % | reads | borne out | died |\n|---|---|---|---|---|---|")
for k in sorted(C, key=lambda k: (k[0], int(k[1].split("-")[-1]), int(k[2].split("-")[-1]))):
    c = C[k]; print(f"| {k[0]} | {k[1].replace('-1-0','0')} | {k[2]} | {c['n']} | {c['out']/c['n']:.2f} | {c['died']/c['n']:.2f} |")
