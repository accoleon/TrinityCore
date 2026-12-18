import sqlite3,json,collections,statistics
T0,T1,T2=map(int,open('/tmp/r2/T').read().split())
D={}
for s in 'abcd':
    con=sqlite3.connect(f"file:/home/accoleon/wowmidnight/stacks/active/i1892{s}/logs/worldserver/bots-events.sqlite?mode=ro",uri=True)
    run=con.execute("select max(run_id) from event").fetchone()[0]
    for t,guid,p in con.execute("select t,guid,payload from event where run_id=? and subsystem='Guide' and feature='quest' and type='turned_in' and t>=? and t<?",(run,T0,T2)):
        q=json.loads(p).get('quest'); D.setdefault(q,{}).setdefault(s,[]).append(((t-T0)/60000,guid))
rows=[]
for q,d in D.items():
    if sum(len(v) for v in d.values())>=12: rows.append((min(min(x[0] for x in v) for v in d.values()),q,d))
rows.sort()
print("quest | per slice n, median min since stage [a0 b0 c100 d100]")
for _,q,d in rows[:40]:
    print(q," ".join(f"{s}:{len(d.get(s,[]))}@{statistics.median(x[0] for x in d[s]):.1f}" if s in d else f"{s}:0" for s in 'abcd'))
