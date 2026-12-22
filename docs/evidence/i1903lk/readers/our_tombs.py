"""our_tombs.py DB RUN NAMES.json LEVEL: the party side of the tombs in a stored archive. A volley is the member's first 1241464 damage less 2 s (its period) in a party; per tomb creature 246591:
seconds from the volley to its death, damage and dealers, first hit, and who dealt it."""
import json, sqlite3, sys, collections as C, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = json.load(open(sys.argv[3])); LV = int(sys.argv[4]); md = lambda v: round(st.median(v), 2) if v else None
lv = {json.loads(p)["holder"][-2:]: json.loads(p)["level"] for p, in c.execute("select payload from event where run_id=? and type='keystone' and json_extract(payload,'$.result')='running'", (R,))}
D = C.defaultdict(list); V = C.defaultdict(list); A = []; tot = C.Counter(); share = C.Counter()
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='damage' and type='done' and json_extract(payload,'$.target_entry')=246591 order by t", (R,)):
    d = json.loads(p); D[n.get(str(g), '??')[-2:], d["target_guid"]].append((t, n.get(str(g), "?"), d["amount"], d["killed"]))
for t, g in c.execute("select t,guid from event where run_id=? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464 order by t", (R,)): V[n.get(str(g), "??")[-2:]].append(t - 2000)
for u, x in D.items():
    s = x[0][1][-2:]
    if lv.get(s) != LV: continue
    v = next((y for y in V[s] if -1500 < x[0][0] - y < 9000), None); a = min(v, x[0][0]) if v else x[0][0]; k = x[-1][3]; by = C.Counter()
    for _, w, m, _ in x: by[w[:4]] += m
    for w, m in by.items(): share[w] += m
    A.append(((x[-1][0] - a) / 1000, bool(k), sum(by.values()), len(by), (x[0][0] - a) / 1000))
B = [a for a in A if a[1]]; print(f"run {R} +{LV}: tombs struck {len(A)}, broken {len(B)}: to the death median {md([a[0] for a in B])} s, p90 {sorted(a[0] for a in B)[int(.9 * len(B))]}, damage {md([a[2] for a in B])}, dealers {md([a[3] for a in B])}, first hit {md([a[4] for a in B])}; damage share", {w: round(m / sum(share.values()), 2) for w, m in share.most_common()})
