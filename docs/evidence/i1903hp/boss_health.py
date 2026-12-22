"""boss_health.py DB RUNS: the boss's health in percent at 60, 120, 160 and 200 s of every first pull whose party is whole then (read from the members' hits on it), and the median."""
import json, statistics, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R = collections.defaultdict(list)
for k, t, m, o, run in pulls:
    q = ",".join(map(str, m))
    top = max(json.loads(p)["hp_from"] for p, in c.execute(f"select payload from event where run_id=? and guid in({q}) and type='cast_verified' and payload like '%\"target_entry\":241812%' and t between ? and ?", (run, o, o + 20000)))
    for s in (60, 120, 160, 200):
        if t < s: continue
        p = c.execute(f"select payload from event where run_id=? and guid in({q}) and type='cast_verified' and payload like '%\"target_entry\":241812%' and t between ? and ? order by t desc limit 1", (run, o, o + s * 1000)).fetchone()
        R[s].append(100 * json.loads(p[0])["hp_to"] / top)
print({s: f"median {statistics.median(v):.1f} of {len(v)} ({min(v):.0f}-{max(v):.0f})" for s, v in R.items()})
