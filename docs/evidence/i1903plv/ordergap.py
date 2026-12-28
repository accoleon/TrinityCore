"""ordergap.py DB...: seconds between a Glacial Tomb's death and the next focus order of each dealer that was ordered on it, while another tomb of the wave stands."""
import sqlite3, sys, json, statistics as st
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); unit = {i: (l, e) for i, l, e in c.execute("select id,low,entry from unit")}
    tombs = {}
    for u, i, b, e in c.execute("select unit,instance_id,begin_ms,end_ms from creature_combat"):
        if unit[u][1] == 246591 and e: tombs[(i, unit[u][0])] = (b, e)
    last, gaps = {}, []
    for t, g, i, p in c.execute("select t,guid,instance_id,payload from event_row where type='order' and payload like '%\"kind\":\"target\"%' and payload like '%\"state\":\"issued\"%' order by t"):
        j = json.loads(p); k = (i, last.get(g))
        if k in tombs and t >= tombs[k][1] and t - tombs[k][1] < 3000 and any(q[0] == i and b < tombs[k][1] and e > tombs[k][1] + 1000 for q, (b, e) in tombs.items() if q != k): gaps.append((t - tombs[k][1]) / 1000)
        last[g] = j.get("target_guid")
    print(db[-10:], "orders after a tomb's death", len(gaps), "median", st.median(gaps), "p90", sorted(gaps)[int(.9 * len(gaps))])
