"""Putrid Burst 1245593 (a Rotten Mushroom untouched for 12 s) per pull: when, members alive, how many dead before.

usage: bursts.py DB RUN [FIRST LAST]
"""
import json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
name = dict(c.execute("select guid,name from bot"))
cond = f" and e.id between {int(sys.argv[3])} and {int(sys.argv[4])}" if len(sys.argv) > 3 else ""
lvl = "" 
full = pulls = 0
for e, o, z in c.execute(f"select e.id,e.opened_ms,e.ended_ms from encounter e where e.run_id=? {cond} and exists(select 1 from encounter_target t where t.encounter=e.id and t.entry=241812)", (run,)).fetchall():
    q = ",".join(str(g) for g, in c.execute("select guid from encounter_player where encounter=?", (e,)))
    deaths = [t for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and type='died' and t between ? and ?", (run, o + 2000, (z or o + 400000)))]
    waves = {}
    for t, p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1245593", (run, o, (z or o + 400000))):
        k = next((k for k in waves if abs(k - t) < 1000), t); waves.setdefault(k, []).append(json.loads(p)["original"])
    pulls += 1
    clean = [k for k in waves if not any(d <= k for d in deaths)]
    full += bool(clean)
    print(e, name[int(q.split(',')[0])][-2:], "first death", round((min(deaths) - o) / 1000, 1) if deaths else None,
          "bursts", [(round((k - o) / 1000, 1), len(v), round(sum(v) / len(v) / 1000), "all alive" if k in clean else "after a death") for k, v in sorted(waves.items())])
print(f"{full} of {pulls} pulls with a burst before the first death")
