#!/usr/bin/env python3
"""healing_received.py DB RUN ENC...: healing with absorbs that lands on each living member in the 10 s after each bellow, and in quiet seconds."""
import json, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); nm = dict(c.execute("select guid,name from bot")); by = {}
for enc in map(int, sys.argv[3:]):
    o = c.execute("select opened_ms from encounter where id=?", (enc,)).fetchone()[0]; who = [g for g, in c.execute("select guid from encounter_player where encounter=?", (enc,))]; q = ",".join("?" * len(who))
    dead = [t for t, in c.execute(f"select min(t) from event where run_id=? and feature='death' and type='died' and guid in ({q}) and t>?", (run, *who, o + 2000))][0] or 1 << 60
    heal = [(t, p) for t, p in ((t, json.loads(p)) for t, p in c.execute(f"select t,payload from event where run_id=? and feature='heal' and type='done' and guid in ({q}) and t between ? and ?", (run, *who, o, min(dead, o + 400000))))]
    names = {nm[g] for g in who}
    for n, at in enumerate(range(9000, 400000, 40000), 1):
        if o + at + 10000 > dead: break
        eff = sum(p["effective"] + p["absorbed"] for t, p in heal if o + at <= t < o + at + 10000 and p["target"] in names); raw = sum(p["amount"] for t, p in heal if o + at <= t < o + at + 10000 and p["target"] in names)
        by.setdefault(n, []).append((eff / len(who) / 10, raw / len(who) / 10))
for n, v in by.items(): print(f"bellow {n}: {len(v)} pulls, healing per member per second effective median {st.median(x[0] for x in v) / 1e3:.0f}k, with overhealing {st.median(x[1] for x in v) / 1e3:.0f}k")
