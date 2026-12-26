"""events of one member: ev.py DB RUN INST SPEC FROM TO [counts]"""
import sqlite3,sys,json
from collections import Counter
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run,i=int(sys.argv[2]),int(sys.argv[3]); a,b=float(sys.argv[5]),float(sys.argv[6])
k,s=c.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,i)).fetchone()
g,=c.execute('select guid from keystone_member where keystone_run=? and spec=?',(k,int(sys.argv[4]))).fetchone()
R=c.execute('select t,type,feature,payload from event_row where run_id=? and guid=? and t between ? and ? order by t',(run,g,s+a*1000,s+b*1000)).fetchall()
if len(sys.argv)>7:
    C=Counter()
    for t,ty,f,p in R:
        d=json.loads(p); C[f'{f}.{ty}',str(d.get('name') or d.get('spell_name') or d.get('spell') or '')[:28],str(d.get('reason') or d.get('why') or d.get('gate') or '')[:40]]+=1
    for x,n in C.most_common(int(sys.argv[7])): print(n,*x)
else:
    for t,ty,f,p in R: print(round((t-s)/1000,1),f,ty,p[:230])
