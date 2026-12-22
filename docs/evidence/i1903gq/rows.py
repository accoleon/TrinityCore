#!/usr/bin/env python3
"""rows.py DB: the staged parties' shields as applied (Bot.Debug.SpellHits = 1, kind absorb_apply): each vessel use with its barriers (offset, member, amount, what was left before),
the barriers of deaths, and the sizes of Condensation. DB: the slice's bots-events.sqlite."""
import sqlite3, sys, json, re, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = c.execute("select max(run_id) from run").fetchone()[0]; nm = dict(c.execute("select guid,name from bot"))
q = lambda w: [(t, nm.get(g), json.loads(p)) for t, g, p in c.execute(f"select t,guid,payload from event where run_id={R} and {w} order by t,id")]
use = q("feature='trinket' and type='used' and payload like '%1291894%'"); ap = q("type='spellhit' and payload like '%absorb_apply%'"); dmg = q("feature='damage' and type='taken' and (payload like '%1307578:%' or payload like '%\"killed\":true%')")
for t, h, p in use:
    s = h[-1]; print(f"use by {h}"); left = {}; seen = []
    ev = [(a, 1, v) for a, g, v in ap if v["spell"] == 1307578 and g == h and t <= a < t + 24000] + [(a, 0, (g, v)) for a, g, v in dmg if g and g[-1] == s and t <= a < t + 24000]
    for a, k, v in sorted(ev, key=lambda x: (x[0], x[1])):
        if k:
            m = v["victim"]; print(f"   +{(a - t) / 1000:.2f} s {m:12s} {v['amount'] / 1e3:.0f}k" + (f" (what was left: {left[m] / 1e3:.0f}k)" if left.get(m, 0) > 0 else "") + (" second barrier" if m in seen else "")); left[m] = v["amount"]; seen.append(m)
        else:
            g, d = v; x = re.search(r"1307578:(\d+)", d["absorbs"]); left[g] = left.get(g, 0) - (int(x[1]) if x else 0)
            if d["killed"]: print(f"   +{(a - t) / 1000:.2f} s {g} dies")
    print("   absorbed", round(sum(int(re.search(r'1307578:(\d+)', v[1]['absorbs'])[1]) for a, k, v in ev if not k and '1307578:' in v[1]['absorbs']) / 1e3), "k, left", {m: round(x / 1e3) for m, x in left.items() if x > 1000})
C = [(v["victim"][:4], v["amount"]) for _, _, v in ap if v["spell"] == 1300642]; P = ("Kuko", "Tufl", "Tret", "Saed"); n = [a for m, a in C if m in P]; lo = [a for a in n if a < 1.6 * min(n)]; hi = [a for a in n if a >= 1.6 * min(n)]
print("Condensation", len(C), "applied; on the four that are not the tank", len(n), "| normal", round(st.median(lo)), "critical", round(st.median(hi)) if hi else None, "ratio", round(st.median(hi) / st.median(lo), 2) if hi else None, f"critical share {len(hi) / len(n):.0%}", "| victims", dict(collections.Counter(v["victim"][:4] for _, _, v in ap if v["spell"] == 1300642)))
