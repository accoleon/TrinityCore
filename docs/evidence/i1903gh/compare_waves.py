#!/usr/bin/env python3
"""compare_waves.py LABEL:DB:RUN:ID,ID.. ...: the first pull of each party per build: first death, boss percent there and at the end, party damage a second, raid cooldowns per bellow, health before each bellow. Deaths in the first second (the boss's swing after the teleport) are left out."""
import bisect, collections, json, re, sqlite3, statistics as st, sys
RAID = {108280: "Healing Tide", 98008: "Spirit Link", 97462: "Rallying Cry"}
for arg in sys.argv[1:]:
    label, db, run, ids = arg.split(":"); run = int(run); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); nm = dict(c.execute("select guid,name from bot")); rows = []; cds = collections.defaultdict(collections.Counter); hp = collections.defaultdict(list); reach = collections.Counter()
    for enc in map(int, ids.split(",")):
        o = c.execute("select opened_ms from encounter where id=?", (enc,)).fetchone()[0]; who = [g for g, in c.execute("select guid from encounter_player where encounter=?", (enc,))]; q = ",".join("?" * len(who)); end = c.execute("select ended_ms from encounter where id=?", (enc,)).fetchone()[0]
        nx = c.execute("select min(opened_ms) from encounter where run_id=? and id>? and id in (select encounter from encounter_player where guid=?)", (run, enc, who[0])).fetchone()[0]
        if nx: end = min(end, nx)
        dead = [(t, g) for t, g in c.execute(f"select t,guid from event where run_id=? and feature='death' and type='died' and guid in ({q}) and t between ? and ? order by t", (run, *who, o + 1000, end + 2000))]
        dmg = [(t, json.loads(p)) for t, p in c.execute(f"select t,payload from event where run_id=? and feature='damage' and type='done' and guid in ({q}) and t between ? and ? and payload like '%\"target_entry\":241812,%' order by t", (run, *who, o, end))]
        pool = 198195520; first = dead[0][0] if dead else end; to = lambda x: sum(p["amount"] for t, p in dmg if t <= x)
        took = [json.loads(p) for p, in c.execute("select payload from event where run_id=? and guid=? and type='taken' and t between ? and ?", (run, dead[0][1], first - 6000, first + 50))] if dead else []
        by = collections.Counter()
        for p in took: by[p["spell"]] += p.get("damage", 0) + p.get("absorbed", 0)
        cause = {1234681: "Ravenous Bellow", 1235125: "Hearty Bellow", 1234734: "Spoiled Supplies", 1245593: "Putrid Burst", 1235405: "Bonespiked", 0: "melee"}.get(by.most_common(1)[0][0], str(by.most_common(1)[0][0])) if by else "-"
        rows.append(((first - o) / 1000, 100 - to(first) / pool * 100, 100 - to(end) / pool * 100, (end - o) / 1000, to(first) / ((first - o) / 1000), cause))
        fired = {(json.loads(p)["spell"], round(t / 2000)) : t for t, p in c.execute(f"select t,payload from event where run_id=? and feature='controller' and type='order' and guid in ({q}) and t between ? and ? and payload like '%\"state\":\"fired\"%' and payload like '%group_cooldown%'", (run, *who, o, end))}
        for n in range(1, 8):
            at = o + 9000 + (n - 1) * 40000
            if at > end: break
            reach[n] += 1
            for s in {s for (s, _), t in fired.items() if at - 4000 <= t <= at + 8000}: cds[n][RAID.get(s, str(s))] += 1
    m = lambda i: st.median(r[i] for r in rows)
    print(f"\n{label}: {len(rows)} first pulls; median first death {m(0):.0f} s, boss there {m(1):.0f} percent, boss at the end {m(2):.0f} percent, length {m(3):.0f} s, damage to the boss until the first death {m(4) / 1e3:.0f}k a second; first deaths {dict(collections.Counter(r[5] for r in rows))}")
    print("  first deaths at " + ", ".join(f"{r[0]:.0f} s ({r[1]:.0f}%)" for r in sorted(rows)))
    for n in sorted(reach): print(f"  bellow {n}: reached by {reach[n]}, raid cooldowns {dict(cds[n])}")
