"""stays.py DB... [--until S]: dealers that stay in a Pulverize to break another member's prison (`stay_for_prison`), free themselves or not, and what
became of them; and every member hit: was it rooted at the hit, how long after its root ended."""
import sys, json, sqlite3, collections
until = 100000; a = sys.argv[1:]
if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
N, H, D = collections.Counter(), collections.Counter(), collections.Counter()
for db in a:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    for kid, i, s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?", (R,)).fetchall():
        role = dict(q.execute("select guid,role from keystone_member where keystone_run=?", (kid,)))
        root = collections.defaultdict(list); stay = []; dfn = collections.defaultdict(list)
        for t, g, ty, p in q.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t<? and (type='hazard' or (type='defensive')) order by t", (R, i, s + until * 1000)):
            d = json.loads(p); w = d.get("what")
            if ty == "defensive": dfn[g].append((t, d.get("spell_name")))
            elif w in ("root_held", "root_ended"): root[g].append((t, w == "root_held"))
            elif w == "stay_for_prison" and d.get("spell_id") == 1240280: stay.append((t, g))
        def held(g, t):
            L = [x for x in root[g] if x[0] <= t]; return (L[-1][1], (t - L[-1][0]) / 1000) if L else (False, 999)
        hits = [(t, g, k) for t, g, k in q.execute("select t,guid,killed from damage_taken where run_id=? and instance_id=? and spell=1240280 and damage+absorbed>0 and t<?", (R, i, s + until * 1000)) if g in role]
        for t, g in stay:
            r = "rooted itself" if held(g, t)[0] else "free"; e = next((e for e in root[g] if e[0] > t and not e[1]), None)
            h = next((h for h in hits if h[1] == g and 0 < h[0] - t < 4600), None)
            N[r, "hit" + (" DEAD" if h[2] else "") if h else "not hit"] += 1
        for t, g, k in hits:
            r, sec = held(g, t - 60)
            stayed = next((x for x in stay if x[1] == g and 0 < t - x[0] < 4600), None)
            H[role[g], "rooted at the hit" if r else f"freed {'<1.5' if sec < 1.5 else '1.5-4' if sec < 4 else '>4'} s before", "stayed" if stayed else "", "DEAD" if k else ""] += 1
            D[role[g], "defensive 0-6 s before" if any(0 <= t - x < 6000 for x, _ in dfn[g]) else "none", "DEAD" if k else ""] += 1
for n, C in (("stay_for_prison", N), ("hits", H), ("defensives of the members hit", D)):
    print(n)
    for k, v in sorted(C.items()): print("  ", v, k)
