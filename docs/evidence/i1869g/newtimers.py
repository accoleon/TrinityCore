#!/usr/bin/env python3
"""New and key timers of one window: calls/window, acted/window, mean us, p95, max, core_pct.
usage: newtimers.py <bots-events.sqlite> <from local> <to local> [timer ...]"""
import json, sqlite3, sys, time, collections
from datetime import datetime
def ms(s): return int(time.mktime(datetime.strptime(s, "%Y-%m-%d %H:%M:%S").timetuple()) * 1000)
db, a, b, *names = sys.argv[1:]
names = names or ["unit_aura_update", "creature_move_caps", "hazard_scan", "dungeon_party_gathered", "rotation_kick_spell", "ai_update"]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
by = collections.defaultdict(list)
for (p,) in con.execute("SELECT payload FROM event WHERE subsystem='Debug' AND feature='perf' AND type='window' AND t>=? AND t<?", (ms(a), ms(b))):
    d = json.loads(p); by[d["timer"]].append(d)
print("timer\tcalls/win\tacted/win\tacted%\tmean_us\tp95_med\tmax_us\tcore_pct")
for n in names:
    ws = by.get(n, [])
    if not ws: print(f"{n}\t-"); continue
    k = len(ws); c = sum(w["calls"] for w in ws); ac = sum(w.get("acted", 0) for w in ws); tot = sum(w["total_us"] for w in ws)
    p95 = sorted(w["p95_us"] for w in ws)[k // 2]
    print(f"{n}\t{c/k:.0f}\t{ac/k:.0f}\t{100*ac/max(c,1):.1f}\t{tot/max(c,1):.2f}\t{p95}\t{max(w['max_us'] for w in ws)}\t{sum(w['core_pct'] for w in ws)/k:.1f}")
