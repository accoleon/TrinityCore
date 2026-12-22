"""threat.py: at each threat hold of 0-12 s after our stands: the dealer's and the tank's threat on the creature that caused it, s from the stand and from the pack's arrival;
and per stand the damage a creature the dealers and the tank deal in the first 5 and 10 s, with the tank's from the archive's `done` rows."""
import sqlite3
from latency import *
R = []; per = defaultdict(list)
for q in G["ours"]:
    p = pack70(q); path, run, start, group = q.db; con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True); t0 = start + int(q.S * 1000)
    s = next(s for s in L.ours(q.key) if s.start == start and s.group == group)
    for g, m in s.guids.items():
        if m["spec"] not in DPS: continue
        for t, pl in con.execute("select t,payload from event where guid=? and t between ? and ? and type='threat_hold'", (g, t0, t0 + 12000)):
            d = json.loads(pl)
            if d["what"] == "hold_ceiling": R.append((m["spec"], (t - t0) / 1000, p, d["mine"], d["hers"], d["share_pct"], d.get("enemies", 1)))
    for lo, hi in ((0, 5), (5, 10), (10, 20)):
        n = st.mean(max(1, q.alive(k)) for k in range(lo, hi))
        for sp in SPECS: per[lo, sp].append(sum(x[2] for x in q.dmg[sp] if lo <= x[0] < hi) / (hi - lo) / n / 1e3)
print("holds at the ceiling, 0-12 s:", len(R), "of", len(G["ours"]), "stands")
for sp in DPS:
    v = [r for r in R if r[0] == sp]
    if v: print(f"  {sp:14s}{len(v):4d}: s from the stand {qu([r[1] for r in v])}; dealer's threat {med([r[3] for r in v]) / 1e3:.0f}k, tank's {med([r[4] for r in v]) / 1e3:.0f}k (quarter {st.quantiles([r[4] for r in v], n=4)[0] / 1e3:.0f}k), tank's under 100k in {sum(r[4] < 1e5 for r in v)}; share {qu([min(r[5], 9999) for r in v])}%")
print("damage a second on one creature (all strikes over the living), k, median")
for lo in (0, 5, 10): print(f"  from {lo:2d} s: " + ", ".join(f"{sp.split('-')[1]} {med(per[lo, sp]):.0f} (nine tenths {sorted(per[lo, sp])[len(per[lo, sp]) * 9 // 10]:.0f})" for sp in SPECS))
