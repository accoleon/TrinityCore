#!/usr/bin/env python3
"""ours_supplies.py DB RUN [FIRST LAST]: Spoiled Supplies 1234734 in our pulls: hit after reductions, hits per member per cast."""
import collections, json, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); lo, hi = (int(x) for x in (sys.argv[3:5] or (0, 10**9)))
nm = dict(c.execute("select guid,name from bot")); most = collections.Counter(); sizes = []; amounts = []
for enc, o in c.execute("select id,opened_ms from encounter where run_id=? and encounter_id=3207 and id between ? and ?" if "run_id" in [x[1] for x in c.execute("pragma table_info(encounter)")] else "select id,opened_ms from encounter where ? and id between ? and ?", (run, lo, hi)).fetchall():
    who = [g for g, in c.execute("select guid from encounter_player where encounter=?", (enc,))]; q = ",".join("?" * len(who)); casts = []
    if not who: continue
    for t, g, p in c.execute(f"select t,guid,payload from event where run_id=? and type='taken' and guid in ({q}) and t between ? and ? and payload like '%\"spell\":1234734,%' order by t", (run, *who, o, o + 400000)):
        if not casts or t - casts[-1][0][0] > 15000: casts.append([])
        casts[-1].append((t, g)); amounts.append(json.loads(p)["original"])
    for k in casts:
        n = collections.Counter(g for _, g in k); most[max(n.values())] += 1; sizes.append(len(k))
        print(f"{enc} {nm[who[0]][-2:]} {(k[0][0] - o) / 1000:.1f} s: {len(k)} hits: " + ", ".join(f"{nm[g][:-2]} x{v}" for g, v in n.most_common()))
print("after reductions median", round(st.median(amounts) / 1e3), "k; casts by the most hits one member took:", dict(most))
