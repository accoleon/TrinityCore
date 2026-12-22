"""state.py DB [NAMEPREFIX] -> per +24 party: seconds since the key, the first stand, deaths, wipes"""
import sqlite3,json,sys,time
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True,timeout=30)
run=c.execute('select max(run_id) from event').fetchone()[0]; names=dict(c.execute('select guid,name from bot'))
now=c.execute('select max(t) from event where run_id=?',(run,)).fetchone()[0]
K={}
for g,t,p in c.execute("select guid,t,payload from event where run_id=? and feature='run' and type='keystone'",(run,)):
    if json.loads(p).get('result')=='running': K.setdefault(names[g][-2:],t)
print('run',run)
for s,k in sorted(K.items()):
    mem=[g for g,n in names.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=','.join(map(str,mem))
    st=[(t-k)/1000 for t,p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='pull' and type='chain' and t>? order by t",(run,k)) if json.loads(p).get('result')=='stand']
    d=[round((t-k)/1000,1) for t, in c.execute(f"select t from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t>? order by t",(run,k))]
    print(s,'since key %.0f'%((now-k)/1000),'stands',[round(x,1) for x in st][:3],'deaths',d[:8])
