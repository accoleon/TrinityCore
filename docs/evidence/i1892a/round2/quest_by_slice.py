import sqlite3,json,sys,collections
T0,T1,T2=map(int,open('/tmp/r2/T').read().split())
res={}
for s in 'abcd':
    con=sqlite3.connect(f"file:/home/accoleon/wowmidnight/stacks/active/i1892{s}/logs/worldserver/bots-events.sqlite?mode=ro",uri=True)
    run=con.execute("select max(run_id) from event").fetchone()[0]
    c=collections.Counter(); g=collections.Counter()
    for guid,p in con.execute("select guid,payload from event where run_id=? and subsystem='Guide' and feature='quest' and type='turned_in' and t>=? and t<?",(run,T1,T2)):
        q=json.loads(p).get('quest') or json.loads(p).get('quest_id'); c[q]+=1; g[guid]+=1
    res[s]=(c,g)
qs=set()
for s in res: qs|=set(res[s][0])
print("quest  a(0) b(0) c(100) d(100)")
for q in sorted(qs,key=lambda q:-sum(res[s][0][q] for s in res)):
    print(q,[res[s][0][q] for s in 'abcd'])
    if sum(res[s][0][q] for s in res)<8: break
print("bots by turnins>0 per slice:",[len(res[s][1]) for s in 'abcd'])
bots=set()
for s in res: bots|=set(res[s][1])
d=[(sum(res[s][1][b] for s in 'ab'),sum(res[s][1][b] for s in 'cd'),b) for b in bots]
d.sort(key=lambda x:x[0]-x[1])
print("bot guid: (0 sum, 100 sum) most negative/positive diffs"); print(d[:6],d[-6:])
