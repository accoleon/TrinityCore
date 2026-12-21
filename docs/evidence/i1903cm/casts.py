#!/usr/bin/env python3
"""The healer's casts from the first stand to its death or WINDOW_S: heals on itself / on others, damage casts (Chain
Lightning 188443, Flame Shock 470411, Lava Burst 51505, Lightning Bolt 188196), pooled over the parties.
Usage: casts.py DB RUN WINDOW_S SUFFIX..."""
import collections, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); win = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
HEALS = {61295: "Riptide", 73685: "Unleash Life", 1064: "Chain Heal", 77472: "Healing Wave", 8004: "Healing Surge"}
DMG = {188443: "Chain Lightning", 470411: "Flame Shock", 51505: "Lava Burst", 188196: "Lightning Bolt"}
c, alive = collections.Counter(), 0.0
for suf in sys.argv[4:]:
    h = inv.get("Kukokarn"[:12 - len(suf)] + suf); tank = inv.get("Viadok"[:12 - len(suf)] + suf)
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, tank)).fetchone()[0]
    if not st:
        continue
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, h, st)).fetchone()[0]
    end = min(td or st + win, st + win); alive += (end - st) / 1000
    hn = "Kukokarn"[:12 - len(suf)] + suf
    for sp, tg in db.execute("SELECT json_extract(payload,'$.spell'), json_extract(payload,'$.target') FROM event WHERE run_id=? AND guid=? AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t>=? AND t<=?", (run, h, st, end)):
        if sp in HEALS:
            c[(HEALS[sp], "self" if tg == hn else "other")] += 1
        elif sp in DMG:
            c[(DMG[sp], "-")] += 1
print(f"{alive:.0f} healer-alive s; per minute alive: " + ", ".join(f"{k[0]}>{k[1]} {v * 60 / alive:.1f}" for k, v in sorted(c.items())))
s = sum(v for k, v in c.items() if k[1] == "self"); o = sum(v for k, v in c.items() if k[1] == "other"); d = sum(v for k, v in c.items() if k[1] == "-")
print(f"heals on itself {s} ({100 * s / max(1, s + o):.0f}% of direct heals), on others {o}, damage casts {d} ({d * 60 / alive:.1f}/min)")
