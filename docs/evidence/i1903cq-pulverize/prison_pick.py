"""prison_pick.py DB.. [--until S]: what a rooted dealer whose escape has begun made of its own prison (`target/prison_pick`), and the seconds it stood
rooted in the cast with no target, with its own or another tomb, or with another creature for its target."""
import sys, json, sqlite3, collections
from tombs import tombs
a = sys.argv[1:]; until = 100000
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    un = dict(q.execute("select id,entry from unit")); C, P = collections.Counter(), collections.Counter()
    for r in tombs(db, until)[1]:
        if r["role"] != "dps" or not r["land"] or not r["inside"]: continue
        i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (r["key"],)).fetchone()
        g = next(g for g, n in q.execute("select guid,name from keystone_member where keystone_run=?", (r["key"],)) if n == r["name"])
        t0 = s + r["t"] * 1000; land = t0 + r["land"] * 1000; end = min(t0 + (r["end"] or 99) * 1000, land)
        gr = [t for t, in q.execute("select t from event_row where run_id=? and guid=? and t between ? and ? and type='hazard' and payload like '%\"what\":\"ground\"%' and payload like '%1240280%'", (R, g, land - 4300, end))]
        if not gr or end - gr[0] < 500: continue
        picks = [(round((t - land) / 1000, 1), json.loads(p)) for t, p in q.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and type='prison_pick' order by t", (R, g, gr[0] - 100, end + 100))]
        for _, d in picks: P[d["pick"]] += 1
        T = [un.get(t, "none") for t, in q.execute("select target from member_sample where run_id=? and guid=? and t between ? and ?", (R, g, gr[0] + 300, end))]
        for t in T: C[t] += .5
        if "none" in T: print("  no target: key", r["key"], r["name"], round(r["t"]), "stood", r["end"], "strike", r["land"], "hit", r["hit"], [(t, d["pick"], round(d["yd"], 1), d["melee"], d["los"]) for t, d in picks])
    print(db.split("/")[-1], "seconds by target entry", dict(C), "picks", dict(P))
