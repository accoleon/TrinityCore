"""around.py DB KEY SEC0 SEC1 [RE]: the group's and the tank's decision rows of a key between two seconds, short"""
import sqlite3,sys,json,re
db,key,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); rx=re.compile(sys.argv[5] if len(sys.argv)>5 else '.')
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
run,st=c.execute('select run_id,started_ms from keystone_run where id=?',(key,)).fetchone()
M={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(key,))}
last={}
for t,g,s,f,ty,x,y,p in c.execute(f"select t,guid,subsystem,feature,type,x,y,payload from event_row where run_id=? and guid in ({','.join(map(str,M))}) and t between ? and ? order by t",(run,st+int(a*1000),st+int(b*1000))):
    k=f'{s}.{f}.{ty}'
    if not rx.search(k): continue
    print(round((t-st)/1000,1),M[g][1],k,f'({x:.0f},{y:.0f})' if x else '',p[:int(sys.argv[6]) if len(sys.argv)>6 else 330])
