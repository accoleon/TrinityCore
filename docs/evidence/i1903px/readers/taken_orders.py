"""taken_orders.py SET..: accepted defensive orders that another own defensive's cast closed before their own spell went out, and whether the hit then was projected to kill"""
import sqlite3,sys,json,collections
for S in sys.argv[1:]:
    c=sqlite3.connect(f'/tmp/px/{S}/ev.sqlite'); acc={}; n=0; T=collections.Counter(); k=0; ex=[]
    for t,run,inst,p in c.execute("select t,run_id,instance_id,payload from event_row where type='order' and payload like '%\"kind\":\"defensive\"%' order by t"):
        p=json.loads(p); i=(run,inst,p['order_id'])
        if p['state']=='accepted': acc[i]=p['spell']
        if p['state']=='fired' and i in acc:
            n+=1
            if acc[i]!=p['spell']:
                dead=p['projected_pct']<=0; T[acc[i],p['spell'],dead]+=1; k+=dead
            acc.pop(i)
    print(S,'accepted orders fired',n,'by another spell',sum(T.values()),'of them on a hit projected to kill',k); 
    for a,b in T.most_common(12): print('   ordered',a[0],'cast',a[1],'kills' if a[2] else '',b)
