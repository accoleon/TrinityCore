#!/usr/bin/env python3
"""channel.py DB [RUN]: each vessel use (1291894, a 2 s channel): the barriers of its five spirits by offset (1.6 .. 3.6 s) and the direct hits its caster took in the 2 s."""
import sqlite3, sys, json
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]) if len(sys.argv) > 2 else c.execute("select max(run_id) from run").fetchone()[0]
nm = dict(c.execute("select guid,name from bot")); tally = {}
for t0, g in c.execute(f"select t,guid from event where run_id={R} and feature='trinket' and type='used' and payload like '%1291894%' order by t").fetchall():
    last = c.execute(f"select max(t) from event where run_id={R} and guid={g}").fetchone()[0]
    if last - t0 < 5000: continue  # the caster logged out during the use
    b = [(t - t0, json.loads(p)["victim"]) for t, p in c.execute(f"select t,payload from event where run_id={R} and type='spellhit' and payload like '%\"spell\":1307578%' and t between {t0} and {t0 + 3800}")]
    got = [o for o in range(5) if any(v[-1] == nm[g][-1] and -20 <= t - 1600 - 500 * o <= 150 for t, v in b)]
    h = [(round((t - t0) / 1e3, 2), d["kind"], d["spell"], d["source"], d["health_removed"]) for t, p in c.execute(f"select t,payload from event where run_id={R} and guid={g} and feature='damage' and type='taken' and t between {t0} and {t0 + 2000} order by t") for d in [json.loads(p)] if d["kind"] != "periodic" and d["health_removed"]]
    died = c.execute(f"select 1 from event where run_id={R} and guid={g} and feature='death' and type='died' and t between {t0} and {t0 + 3650}").fetchone()
    k = "direct spell hit" if h and all(x[1] != "melee" for x in h) else "melee hit" if h else "no hit"
    tally.setdefault(k, []).append(len(got)); print(nm[g], "spirits", len(got), got, "caster died" if died else "", h)
print("spirits by use:", tally)
