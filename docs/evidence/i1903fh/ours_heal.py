#!/usr/bin/env python3
"""Our +24 party's healing before overhealing, k a second, from each Hoardmonger pull to its first death: by healer role and target. ours_heal.py DB"""
import json, sqlite3, statistics as st, sys
from collections import defaultdict
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); out = defaultdict(list); secs = []
for eid, run, a, b in c.execute("select id, run_id, opened_ms, ended_ms from encounter where difficulty=8 and encounter_id=3207").fetchall():
    m = {g: (s, r) for g, s, r in c.execute("select guid, spec, role from encounter_player where encounter=?", (eid,))}
    d = [t for t, in c.execute("select t_ms from encounter_death where encounter=? order by t_ms", (eid,))]
    d = [x if x > 1e9 else a + x for x in d]; end = min(d + [b]); n = (end - a) / 1000
    if n < 25 or len(m) < 5: continue
    secs.append(n); r = defaultdict(float)
    for g, p in c.execute(f"select guid, payload from event where type='done' and subsystem='Combat' and feature='heal' and run_id=? and t between ? and ? and guid in ({','.join(map(str, m))})", (run, a, end)):
        j = json.loads(p); tg = int(str(j["target_guid"]).split("-")[-1], 16) if j["target_guid"].startswith("Player") else 0
        if tg not in m: continue
        k = (str(m[g][0]), "self" if tg == g else m[tg][1]); r[k] += j["amount"]; r[k + ("eff",)] += j["effective"]
    for k in {k for k in r if len(k) == 2}: out[k].append((r[k] / n / 1e3, r[k + ("eff",)] / n / 1e3))
print(len(secs), "pulls, median seconds to the first death", st.median(secs))
for k, v in sorted(out.items()): print(k, f"{len(v)} pulls: raw median {st.median(x for x, _ in v):.0f}k/s, effective {st.median(y for _, y in v):.0f}k/s")
