#!/usr/bin/env python3
"""Per death before the first wipe: the healer's picks in the 5 s before it and the dying member's projection.

Usage: deathpicks.py DB[:RUN,..] ...   (window as healsplit.py; needs the healer alive in the 5 s)
Per cast: spell > d (the dying member), s (itself), o (another), - (no friendly target) @ s before the death; per death the
member's health and `projected_pct` (Combat.heal.projection) at 4, 3, 2 and 1 s before. Then the pooled counts, and per heal
spell the healer's effective and raw healing per landed cast on its first target."""
import bisect, statistics, sys
from collections import Counter, defaultdict
import healsplit as H
m = H.m; C = Counter(); rows = []; amt = defaultdict(list); chain = []
for a in sys.argv[1:]:
    for p in m.Ours(a).parties(24):
        o = p.db; t1 = min(p.wipes[:1] + [p.last]); g = list(p.members); h = p.by_role("healer")[0]
        name = {v["name"]: k for k, v in p.members.items()}
        kills = [(t, k, d) for t, k, d in o.rows(g, "damage", "taken", p.start, t1, p.run) if d.get("killed")]
        hd = [t for t, k, d in kills if k == h]
        casts = [(t - (d.get("read_ms") or 0), d["spell"], name.get(d.get("target")), d) for t, _, d in
                 o.rows([h], "rotation", ("cast_verified", "cast_unverified"), p.start, t1 + 3000, p.run) if d.get("why") not in m.NOT_CAST and d.get("why") != "cancelled_by_core"]
        proj = defaultdict(list)
        for t, _, d in o.rows([h], "heal", "projection", p.start, t1, p.run):
            proj[d["member_guid"]].append((t, d["now_pct"], d["projected_pct"]))
        hd_rows = o.rows([h], "heal", "done", p.start, t1, p.run)
        for t, _, d in hd_rows:
            if not d.get("periodic") and d["spell"] in (77472, 1064, 61295, 73685): amt[d["spell"]].append((d["amount"] + 0, d["effective"], d["target_max_hp"]))
        for t, k, d in kills:
            if any(t - 5000 < x <= t for x in hd if k != h): continue
            C["deaths"] += 1
            w = [x for x in casts if t - 5000 <= x[0] <= t - 100]
            f = lambda x: "d" if x[2] == k and x[1] not in (188443, 188196, 51505) else "s" if x[2] == h else "o" if x[2] else "-"
            late = [x for x in w if x[0] <= t - 700]
            if any(x[1] == 77130 for x in w if x[0] >= t - 3500): C["Purify Spirit in the last 3.5 s"] += 1
            if any(x[1] in (77472, 8004) and x[2] == k for x in w): C["Healing Wave on the dying member in 5 s"] += 1
            if any(x[1] == 1064 for x in w): C["Chain Heal in 5 s"] += 1
            if any(x[1] in H.DMG for x in w): C["damage spell in 5 s"] += 1
            pr = []
            for s in (4, 3, 2, 1):
                v = [x for x in proj[k] if x[0] <= t - 1000 * s and x[0] > t - 1000 * s - 1500]
                pr.append(f"{v[-1][1]:.0f}>{v[-1][2]:.0f}" if v else "-")
                if v and v[-1][2] <= 35: C[f"projected 35 or less at -{s} s"] += 1
            rows.append((p.suffix, (t - p.start) / 1000, p.members[k]["role"], d.get("source"), d.get("spell"), " ".join(f"{x[1]}>{f(x)}@{(x[0]-t)/1000:.1f}" for x in w), " ".join(pr)))
for r in rows: print(f"- {r[0]} {r[1]:.1f} {r[2]} by {r[3]} {r[4]}: {r[5]} | {r[6]}")
print(); [print(f"{k}: {v}") for k, v in C.most_common()]
for s, v in amt.items(): print(s, "hits", len(v), "raw median k", round(statistics.median(x[0] for x in v) / 1e3), "p75", round(sorted(x[0] for x in v)[len(v) * 3 // 4] / 1e3), "effective median", round(statistics.median(x[1] for x in v) / 1e3), "max hp", round(statistics.median(x[2] for x in v) / 1e3))
