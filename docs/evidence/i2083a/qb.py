import sqlite3,time,sys
Q={'one key hits':"select t,guid,payload from event where guid in ({g}) and t between {a} and {b} and feature='damage' and type in ('done') order by t",
 'one key all rows':"select t,id,feature,type,payload,x,y from event where run_id=2 and t between {a} and {b} and guid in ({g})",
 'kind over the archive':"select t,guid,payload from event where subsystem='Group' and feature='run' and type='keystone' order by t",
 'all hits taken':"select t,guid,payload from event where subsystem='Combat' and feature='damage' and type='taken' order by t"}
T="select d.t,d.guid,d.spell,d.amount,d.flags,u.guid,u.entry from damage_done d left join unit u on u.id=d.target where d.guid in ({g}) and d.t between {a} and {b} order by d.t"
old=sqlite3.connect(f'file:{W}/a/ry.sqlite?mode=ro'.replace('{W}',sys.argv[1]),uri=True) if 0 else sqlite3.connect(sys.argv[1]+'/a/ry.sqlite')
new=sqlite3.connect(sys.argv[1]+'/b/ry.sqlite')
import json
r=[(t,json.loads(p)) for t,p in old.execute("select t,payload from event where feature='run' and type='keystone' and subsystem='Group' order by t")]
t0,d=next((t,d) for t,d in r if d.get('result')=='running')
g=','.join(str(x) for x,in old.execute("select distinct guid from event where subsystem='Group' and feature='run' and type='enter' and json_extract(payload,'$.group')=?",(d['group'],)) if x)
f=dict(g=g,a=t0,b=t0+2000000)
for n,q in Q.items():
    out=[]
    for c in (old,new):
        best=9
        for _ in range(3):
            s=time.perf_counter(); k=len(c.execute(q.format(**f)).fetchall()); best=min(best,time.perf_counter()-s)
        out.append((k,round(best*1000)))
    print(n,'rows, ms: old',out[0],'new',out[1])
s=time.perf_counter(); k=len(new.execute(T.format(**f)).fetchall()); print('one key hits, typed columns',k,round((time.perf_counter()-s)*1000))
