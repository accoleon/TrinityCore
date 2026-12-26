"""What a dispeller did between the issue and the busy refusal of an order for a deadly aura (100 percent of health or more). busy.py DB:RUN"""
import json,sqlite3,sys
p,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    iss={}
    for t,g,pl in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"kind\":\"dispel\"%' order by id",(run,i)).fetchall():
        d=json.loads(pl)
        if d['state']=='issued': iss[d['order_id']]=t
        elif d['state']=='refused' and d['reason']=='busy' and (d.get('loss_pct') or 0)>=100 and d['order_id'] in iss:
            t0=iss[d['order_id']]; did=[]
            for t1,ty,q in c.execute("select t,feature||'.'||type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in ('blow_heal','full_heal','cast','cast_verified','root_free','move_ability','interrupt') order by id",(run,g,t0-1500,t)):
                e=json.loads(q); did.append((t1-t0,ty.split('.')[1],e.get('what') or e.get('kind') or '',e.get('spell'),e.get('cast_ms','')))
            print(M[g][0],'%.1f'%((t0-s)/1000),d.get('spell_name'),'on',d.get('target'),'loss',round(d['loss_pct']),'refused after',t-t0,'|',did)
