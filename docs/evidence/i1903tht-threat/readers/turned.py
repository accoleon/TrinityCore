# threat_turned rows with a death of that member within 12 s, and dealers' deadly turns: chance the new rule refuses the cast named in the row
import sys; sys.path.insert(0,'tht')
from replay import *
for s in 'fgh':
    d,spec,sw,casts=load(s)
    tk={i:a for i,a in d.execute('select instance_id,started_ms from keystone_run')}
    dead=collections.defaultdict(list)
    for g,t in d.execute("select guid,t from event_row where feature='death' and type='died'"): dead[g].append(t)
    n=collections.Counter()
    for g,t,i,p in d.execute("select guid,t,instance_id,payload from event_row where type='threat_turned' order by t"):
        p=json.loads(p); sp=spec.get(g); v=casts.get((sp,p['spell'])); 
        dt=[x-t for x in dead[g] if 0<=x-t<=12000]
        own=p['on_struck'] and p['spell']
        most=max(p['foreseen'],q(v,.95)*(p['foreseen']/next_of(v))) if own and v and len(v)>9 and next_of(v)>0 else p['foreseen']
        before=p['mine']-p['foreseen']
        cls='no cast of its own within 2 s' if not p['spell'] else 'beside the target' if not own else 'at the target'
        n[cls]+=1
        if own: n['at target: refused by new most' if most+max(0,before)>=1.1*p['tank_before'] else 'at target: not refused (rare hit)']+=1
        if dt: print('zb'+s,i,round((t-tk.get(i,t))/1e3),sp,p['target'],'spell',p['spell'],'mine',round(p['mine']),'tank before',round(p['tank_before']),'foreseen',round(p['foreseen']),'p95',round(most),'on',p['on_struck'],'tank_struck',p['tank_struck'],'dies after',dt[0]/1e3)
    print('zb'+s,dict(n))
