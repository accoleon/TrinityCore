import sqlite3, json, sys, statistics as st
db = sys.argv[1]
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
for run in map(int, sys.argv[2].split(',')):
    rows = c.execute("select t, guid, payload from event where run_id=? and map=33 and subsystem='Group' and json_extract(payload,'$.group') is not null order by t", (run,)).fetchall()
    member, pulls = {}, {}
    for t, g, p in rows:
        d = json.loads(p); member.setdefault(d['group'], set()).add(g)
        if d.get('result') == 'pulling' and d.get('pull_n'): pulls.setdefault(d['group'], []).append((t, d.get('pack', 0), d.get('picker')))
    allr = []
    for grp, ps in sorted(pulls.items()):
        gs = ','.join(str(x) for x in member[grp] if x)
        out = []
        for i, (t0, pk, pick) in enumerate(ps):
            t1 = ps[i+1][0] if i+1 < len(ps) else t0 + 300000
            m = c.execute(f"select max(cast(json_extract(payload,'$.attackers') as int)) from event where run_id=? and map=33 and type='posture' and json_extract(payload,'$.what')='melee' and t>=? and t<? and guid in ({gs})", (run, t0, t1)).fetchone()[0] or 0
            if m > 0: out.append((m, pk, pick))
        allr += out
        if out: print(run, grp[-2:], 'fights', len(out), 'median att', st.median(o[0] for o in out), 'median pack', st.median(o[1] for o in out))
    prox = [o for o in allr if o[2] != 'engaged']
    print(run, 'POOLED fights', len(allr), 'median att', st.median(o[0] for o in allr), 'median pack', st.median(o[1] for o in allr), '| non-engaged picks:', len(prox), 'median att', st.median(o[0] for o in prox), 'pack', st.median(o[1] for o in prox), 'att>pack', sum(o[0] > o[1] for o in prox))
