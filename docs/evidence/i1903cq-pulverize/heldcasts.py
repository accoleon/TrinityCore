"""heldcasts.py DB... [--until S]: casts a second of the damage dealers in a tomb: before the Pulverize cast, during it while they stay for a prison or
no escape has begun, and from the `ground` row (the escape has begun, the member still rooted) to the root's end or the hit."""
import sys, json, sqlite3, collections
from tombs import tombs
until = 100000; a = sys.argv[1:]
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
S, N = collections.Counter(), collections.Counter(); per = collections.defaultdict(collections.Counter)
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    for r in tombs(db, until)[1]:
        if r["role"] != "dps" or not r["land"] or not r["inside"]: continue
        i, s = q.execute("select instance_id,started_ms from keystone_run where id=?", (r["key"],)).fetchone()
        g = next(g for g, n in q.execute("select guid,name from keystone_member where keystone_run=?", (r["key"],)) if n == r["name"])
        t0 = s + r["t"] * 1000; land = t0 + r["land"] * 1000; end = min(t0 + (r["end"] or 99) * 1000, land); c0 = land - 4000
        gr = [t for t, p in q.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and type='hazard' and payload like '%\"what\":\"ground\"%' and payload like '%1240280%'", (R, g, c0 - 200, end))]
        g0 = gr[0] if gr else end
        C = [t - (json.loads(p).get("read_ms") or 0) for t, p in q.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified')", (R, g, t0, end + 700)) if json.loads(p).get("target_entry") in (246591, 241869, 241911, 241872, 241874, 241876, 250478) or json.loads(p).get("why")]
        for n, lo, hi in (("before the cast", t0, min(c0, end)), ("in the cast, no escape begun", c0, min(g0, end)), ("escape begun, still rooted", max(g0, c0), end)):
            if hi > lo: S[n] += (hi - lo) / 1000; k = sum(lo <= t < hi for t in C); N[n] += k; per[r["spec"]][n, "s"] += (hi - lo) / 1000; per[r["spec"]][n, "n"] += k
for n in S: print(f"{n:32s} rooted s {S[n]:.0f} casts {N[n]} a second {N[n]/S[n]:.2f}", {sp: round(c[n, 'n'] / c[n, 's'], 2) for sp, c in per.items() if c[n, 's'] > 3})
