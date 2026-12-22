import sqlite3,json,collections as C,sys
c=sqlite3.connect("file:/tmp/hc/p3.sqlite?mode=ro",uri=True);n=dict(c.execute("select guid,name from bot"));N={v:k for k,v in n.items()};K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=2 and feature='run' and type='keystone' order by t"):
    d=json.loads(p)
    if d['result']=='running' and g in n:K.setdefault(n[g][-2:],t)
J=[]
for t,p in c.execute("select t,payload from event where run_id=2 and feature='pull' and type='engaged' and payload like '%\"spawn_id\":11000565%' order by t"):
    d=json.loads(p);s=d['victim'][-2:]
    if (t-K[s])/1000<700:J.append((t,s,d))
for t,s,d in J:
    v=N[d['victim']];print('==',s,'%.0f s'%((t-K[s])/1000),d['victim'],'spirit (%.0f,%.0f)'%(d['x'],d['y']))
    last=None
    for tt,g,sub,f,ty,x,y,p in c.execute("select t,guid,subsystem,feature,type,x,y,payload from event where run_id=2 and guid=? and t between ? and ? order by t",(v,t-9000,t+300)):
        q=json.loads(p)
        if f in('damage','threat','aura','heal','cooldown') or ty in('cast_verified','rule','white'):continue
        z=' '.join('%s=%s'%(k,q[k]) for k in q if k in('what','role','state','reason','target','target_entry','result','source','spell_name','entry','kind','patrol_yd','why','name','order','cause','distance'))
        l=(f,ty,z)
        if l==last:continue
        last=l;print('   %.1f (%s,%s) %s.%s %s'%((tt-t)/1000,x and round(x),y and round(y),f,ty,z[:170]))
