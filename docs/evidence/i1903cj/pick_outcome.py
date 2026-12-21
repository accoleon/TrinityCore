#!/usr/bin/env python3
"""The Restoration Shaman's heal casts on the Brewmaster with the tank at 90% health or more in the stand's 30 s: the spell,
its projected health at the pick and the tank's lowest health over the next 2.5 s (its `damage.taken` hp readings).

Usage: pick_outcome.py DB RUN:SUFFIX,SUFFIX,... [...]"""
import json, sqlite3, statistics, sys
from collections import Counter
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
rows = []
for arg in sys.argv[2:]:
    run, sufs = arg.split(":"); run = int(run)
    for suf in sufs.split(","):
        tg, h = inv.get("Viadok" + suf), inv.get("Kukokarn" + suf)
        st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tg)).fetchone()
        if not st:
            continue
        hp = [(t, json.loads(p)["hp"] * 100 / json.loads(p)["max_hp"]) for t, p in db.execute(
            "SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t BETWEEN ? AND ?", (run, tg, st[0], st[0] + 40000))]
        for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='cast' AND t BETWEEN ? AND ?", (run, h, st[0], st[0] + 30000)):
            d = json.loads(p)
            if d.get("target", "").startswith("Viadok") and (d.get("now_pct") or 0) >= 90:
                win = [x for u, x in hp if t <= u <= t + 2500]
                rows.append((run, suf, d["spell"], d.get("band_pct"), round(d["projected_pct"]), round(min(win)) if win else None))
print("run | suffix | spell | band | projected % at the pick | tank's lowest health % in the next 2.5 s")
for r in sorted(rows):
    print(" | ".join(str(x) for x in r))
mins = [r[5] for r in rows if r[5] is not None]
print(f"picks {len(rows)}; lowest health in the next 2.5 s: median {statistics.median(mins)}, under 70%: {sum(m < 70 for m in mins)}, under 50%: {sum(m < 50 for m in mins)}")
print("by spell:", dict(Counter(r[2] for r in rows)))
