"""waves.py DB.. [--until S]: the tomb casts with a Pulverize to come, one row a cast: how many tombs, how many dealers the first orders send to how many
of them, the most dealers on one tomb in the first 2 s, tombs with no order in the first 2 s; and the time the first and the last member is free."""
import sys, json, sqlite3, collections, statistics as st
from tombs import tombs
a = sys.argv[1:]; until = 100000; show = "--rows" in a; a = [x for x in a if x != "--rows"]
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    casts = collections.defaultdict(list)
    for r in tombs(db, until)[1]:
        if r["land"] and r["inside"]: casts[r["key"], round((r["t"] + r["land"]) / 2)].append(r)
    out = []
    for (k, _), L in sorted(casts.items()):
        i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (k,)).fetchone(); t0 = s + min(r["t"] for r in L) * 1000
        O = [(t, json.loads(p)) for t, p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='order' and payload like '%\"target_entry\":246591%' and payload like '%\"state\":\"issued\"%'", (R, i, t0 - 100, t0 + 9000))]
        e = [(t, d) for t, d in O if t <= t0 + 2000]; on = collections.Counter(d["target_guid"] for t, d in e)
        ends = sorted(r["end"] or 15 for r in L)
        # the dealers' seconds in the tombs in all, and casts at tombs
        out.append(dict(key=k, t=min(r["t"] for r in L), tombs=len(L), early=len({d["bot"] for t, d in e}), on=len(on), most=max(on.values(), default=0), later=len(O) - len(e), first=ends[0], last=ends[-1], late=sum(r["spare"] < 0 for r in L), roles="".join(sorted(r["role"][0] for r in L)), land=L[0]["land"]))
    if show:
        for o in out: print(o)
    m = lambda f: round(st.mean(f(o) for o in out), 2)
    print(db.split("/")[-1], "tomb casts", len(out), "tombs a cast", m(lambda o: o["tombs"]), "| dealers ordered in 2 s", m(lambda o: o["early"]), "on tombs", m(lambda o: o["on"]), "most on one", m(lambda o: o["most"]),
          "tombs with none", m(lambda o: max(0, o["tombs"] - o["on"])), "| orders after 2 s", m(lambda o: o["later"]), "| first free s", m(lambda o: o["first"]), "last free s", m(lambda o: o["last"]))
