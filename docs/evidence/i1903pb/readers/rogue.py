"""Subtlety Rogue on the ridge in `blood` keys: verified casts a minute and longest time without a finisher, 850 to 1100 s: rogue.py DB:RUN..."""
import json,sqlite3,sys
from collections import Counter
from statistics import mean
F={196819,319175,280719,441776,426591}
for a in sys.argv[1:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); out=[]
    for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='blood'",(run,)).fetchall():
        g,=c.execute('select guid from keystone_member where keystone_run=? and spec=261',(k,)).fetchone(); a0,b0=s+850000,s+1100000
        C=[(t,json.loads(p).get('spell')) for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='cast_verified' and t between ? and ? order by t",(run,g,a0,b0))]
        f=[a0]+[t for t,x in C if x in F]+[b0]; st=[t for t,x in C if x in(197835,53,185438,1752,200758)]
        w=max((sum(u<t<v for t in st),(v-u)/1000) for u,v in zip(f,f[1:]))
        out.append((i,len(f)-2,len(st),w[0]))
    print(a[-30:],'(instance, finishers, builders, most builders in a row without a finisher)',out,'finishers per builder %.2f'%(sum(x[1] for x in out)/max(1,sum(x[2] for x in out))))
