"""holds.py ARCHIVE: the puller's waits at lasting ground on a pull walk (hazard.walk_hold, caller pull_walk) of 1.4 s or longer: key, second, ms held."""
import json, sqlite3, sys
c = sqlite3.connect(sys.argv[1])
member = {g: (k, n) for g, k, n in c.execute("select guid, keystone_run, name from keystone_member")}
start = dict(c.execute("select id, started_ms from keystone_run"))
n = 0
for t, g, p in c.execute("select t, guid, payload from event_row where payload like '%walk_hold%' and payload like '%pull_walk%' order by t"):
    d = json.loads(p)
    if g in member and d.get("held_ms", 0) >= 1400:
        n += 1
        print(member[g][1], round((t - start[member[g][0]]) / 1000), d["held_ms"])
print(n, "rows")
