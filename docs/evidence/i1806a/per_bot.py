"""Per bot: its Group.controller.bot_projection dps against its own damage on Nek'zali over the pull
(Encounter.pull.target_damage, entry 259927, over the pull's duration), pooled per spec over the pulls given.
python3 per_bot.py <bots-events.sqlite> <encounter id>..."""
import json, re, sqlite3, statistics, sys
from collections import defaultdict
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
NEKZALI = 259927
spec_rows = defaultdict(list)
for eid in map(int, sys.argv[2:]):
    o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
    dur = (e - o) / 1000.0
    proj = {}
    for g, p in db.execute("select guid, payload from event where subsystem='Group' and feature='controller' and type='bot_projection' "
                           "and t between ? and ?", (o - 5000, e)):
        proj[g] = json.loads(p)
    meas = {}
    for g, p in db.execute("select guid, payload from event where subsystem='Encounter' and feature='pull' and type='target_damage' "
                           "and t >= ? and t <= ? + 10000", (e - 1000, e)):
        p = json.loads(p)
        if p["encounter"] == eid and p["entry"] == NEKZALI:
            meas[g] = p["amount"] / dur
    for g, p in proj.items():
        if g in meas:
            spec_rows[p["spec"]].append((p["dps"], meas[g], p["build"], p["dps_source"]))
print(f"{'spec':>5} {'n':>3} {'proj':>8} {'measured':>9} {'err%':>6} build/source")
for spec, rows in sorted(spec_rows.items()):
    pr = statistics.mean(r[0] for r in rows); me = statistics.mean(r[1] for r in rows)
    print(f"{spec:>5} {len(rows):>3} {pr:8.0f} {me:9.0f} {100*(pr-me)/me if me else 0:6.1f} {sorted({r[2]+'/'+r[3] for r in rows})}")
