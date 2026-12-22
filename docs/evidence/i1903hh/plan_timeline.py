"""plan_timeline.py DB RUN: per first pull the bellows' hits, the raid cooldowns cast, and each replan's rows as COOLDOWN@bellow."""
import collections, json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); nm = dict(c.execute("select guid,name from bot"))
R = {98008: "SLT", 108280: "HTT", 97462: "RC"}; seen = set()
for e, inst, o, z in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; s = nm[g[0]][-2:]
    if s in seen: continue
    seen.add(s); q = ",".join(map(str, g)); b = []
    for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
        if not b or t - b[-1] > 15000: b.append(t)
    num = lambda t: min(range(1, 12), key=lambda n: abs((b[n - 1] if n <= len(b) else b[-1] + 40100 * (n - len(b))) - t)) if b else 0
    casts = [(t, R[d["spell"]]) for t, p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='order' and feature='controller' and payload like '%\"state\":\"fired\"%' and payload like '%group_cooldown%'", (run, o, z)) for d in [json.loads(p)] if d.get("spell") in R]
    print("==", s, "bellows", [round((t - o) / 1000, 1) for t in b], "cast", [f"{n}@{num(t)}{(t - b[num(t) - 1]) / 1000 if num(t) <= len(b) else 0:+.1f}" for t, n in casts])
    plans = collections.OrderedDict()
    for t, p in c.execute("select t,payload from event where run_id=? and type='cooldown_plan' and t between ? and ? order by t,id", (run, o - 15000, z)):
        d = json.loads(p)
        if d.get("instance") == inst: plans.setdefault(t, []).append(d)
    for t, ds in plans.items():
        rows = []
        for d in ds:
            at = num(t + d["eta_ms"]); w = d["what"]
            if w in ("plan", "expected"): rows.append(f"{'~' if w == 'expected' else ''}{R.get(d.get('spell'), d.get('spell'))}@{at}({d['weight'] / 1e3:.0f}/{d['projected'] / 1e3:.0f})")
            elif w == "outcome":
                if d["status"] != "replanned" : rows.append(f"[{d['status']} {R.get(d.get('spell'), d.get('spell'))}@{at} {d.get('reason', '')}]")
            else: rows.append(f"{w}@{at}({d.get('weight', 0) / 1e3:.0f}/{d.get('projected', 0) / 1e3:.0f} cov {d.get('cover', 0):.2f} heal {d.get('heal_per_sec', 0) / 1e3:.0f})")
        why = {d.get("reason") for d in ds if d["what"] != "outcome" or d["status"] == "replanned"}
        print(f"  {(t - o) / 1000:6.1f} {','.join(map(str, why))}: {' '.join(rows)}")
