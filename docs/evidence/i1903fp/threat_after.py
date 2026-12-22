"""threat_after.py: threat a dealer would hold on one creature against the tank's, by second from the stand, when its major goes at 60% (project.py's `after`) instead of today's second.
Damage on one creature: all strikes over the living creatures, cumulated from -3 s; dealers' threat = damage (Tricks of the Trade sends the Outlaw's to the tank), tank's = damage x the
factor FACTOR: the median of the tank's threat in the archives' `threat_hold` rows (0-20 s, holds and resumes) over the tank's damage on one creature since -8 s. Shown: median, and the tenth of the stands with the highest dealer share, before and after, against the ceiling of an area strike (50% of the tank's)."""
from gate_spec import *
F = []
for q, p in P:
    path, run, start, group = q.db; con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True); t0 = start + int(q.S * 1000); s = next(s for s in L.ours(q.key) if s.start == start and s.group == group)
    cum = {k: sum(sum(x[2] for x in q.dmg["Monk-Brewmaster"] if j <= x[0] < j + 1) / max(1, q.alive(j)) for j in range(-8, k + 1)) for k in range(0, 21)}
    for g, m in s.guids.items():
        if m["spec"] in DPS:
            for t, pl in con.execute("select t,payload from event where guid=? and t between ? and ? and type='threat_hold'", (g, t0, t0 + 20000)):
                h = json.loads(pl).get("hers"); k = (t - t0) // 1000
                if h and cum[k] > 2e4: F.append(h / cum[k])
FACTOR = st.median(F); print(f"tank's threat over its damage on a creature: median {FACTOR:.1f} (quarter {st.quantiles(F, n=4)[0]:.1f}, three quarters {st.quantiles(F, n=4)[2]:.1f}), {len(F)} rows")
for sp in ("Warrior-Arms", "Druid-Feral"):
    D = CD3[KI[sp]][0]; S = defaultdict(list)
    for q, p in P:
        if not any(-3 <= t < 20 and x in M1[sp] for t, x in q.casts[sp]): continue
        a, b = rule(p, "cluster", 60), rule(p, "tank", 70); mine = after = hers = 0
        for k in range(-3, 12):
            n = max(1, q.alive(k)); d = sum(x[2] for x in q.dmg[sp] if k <= x[0] < k + 1) / n; m = mult(KI[sp], n)
            mine += d; after += d * (m if a <= k < b else 1); hers += FACTOR * sum(x[2] for x in q.dmg["Monk-Brewmaster"] if k <= x[0] < k + 1) / n
            if k in (2, 4, 6, 8, 10) and hers: S[k].append((mine / hers, after / hers))
    print(sp, "share of the tank's threat, median / ninth tenth, before -> after: " + "; ".join(f"{k + 1} s {st.median(x for x, _ in v):.0%} / {sorted(x for x, _ in v)[len(v) * 9 // 10]:.0%} -> {st.median(y for _, y in v):.0%} / {sorted(y for _, y in v)[len(v) * 9 // 10]:.0%}" for k, v in S.items()))
