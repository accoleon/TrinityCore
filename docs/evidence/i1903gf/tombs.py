"""tombs.py DB RUN: seconds from a Glacial Tomb's appearance to its death. Appearance: the end of the Avatar's cast 1241463 (`timeline.enemy_cast`), the latest one
no later than the first damage on this Tomb or on any Tomb with a higher guid of the party's instance. Death: the `killed` damage row of its guid. Only Tombs a member
hit are known. The drops and the threat holds are the `target.assist` / `target.threat_hold` rows naming the Tomb."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot"))
I = {i: n[g][-2:] for g, i in c.execute("select distinct guid,json_extract(payload,'$.instance_id') from event where run_id=? and feature='pull' and type='capacity'", (R,)) if g in n}
C = collections.defaultdict(list); H = collections.defaultdict(dict); D = {}; N = collections.Counter()
for t, g, f, ty, p in c.execute("""select t,guid,feature,type,payload from event where run_id=? and ((feature='damage' and type='done' and payload like '%-246591-%')
    or (feature='timeline' and type='enemy_cast' and payload like '%1241463%') or (feature='target' and type in ('assist','threat_hold') and payload like '%"entry":246591%')) order by t""", (R,)):
    s = n.get(g, '??')[-2:]; d = json.loads(p)
    if ty == 'enemy_cast' and d['spell'] == 1241463: C[I.get(d['instance_id'], '??')].append(t)
    elif ty == 'done' and d.get('target_entry') == 246591:
        k = d['target_guid']; H[s].setdefault(k, t)
        if d.get('killed'): D[s, k] = t
    elif ty == 'assist' and d.get('what') == 'drop': N[s[0], 'dropped: ' + d.get('reason', '')[:80]] += 1
    elif ty == 'threat_hold': N[s[0], 'held for threat: ' + d.get('what', '')] += 1
A = collections.defaultdict(list); miss = collections.Counter(); none = collections.Counter()
for s in sorted(H):
    bound = 1e18; x = []
    for k in sorted(H[s], key=lambda g: int(g.split('-')[-1], 16), reverse=True):
        bound = min(bound, H[s][k]); q = [t for t in C[s] if t <= bound + 500]
        if not q: none[s[0]] += 1; continue
        if (s, k) in D: x.append((D[s, k] - q[-1]) / 1000)
        else: miss[s[0]] += 1; miss[s] += 1
    A[s[0]] += x
    print(s, len(C[s]), 'casts,', len(H[s]), 'Tombs hit, killed', len(x), 'not killed', miss[s], 'seconds median %.1f (%.1f-%.1f), over 10 s %d' % (st.median(x), min(x), max(x), sum(v > 10 for v in x)) if x else '')
for l, x in A.items():
    if x: x.sort(); print({'t': '+20', 'u': '+24'}[l], 'killed', len(x), 'not killed', miss[l], 'no cast row', none[l], 'seconds median %.1f, p75 %.1f, p90 %.1f, longest %.1f' % (st.median(x), x[len(x) * 3 // 4], x[len(x) * 9 // 10], x[-1]))
for k, v in N.most_common(12): print(v, *k)
