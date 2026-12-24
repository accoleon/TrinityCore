# what each planner rule does with the recorded conflicts: landed bolts whose members were held by another commitment
import sqlite3,json,sys
from collections import defaultdict,Counter
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
U={i:l for i,l in q.execute("select id,low from unit")}
HEAL=1297696
R=Counter()
for i,s in q.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
    rows=[(t,y,json.loads(p)) for t,y,p in q.execute("select t,type,payload from event_row where coalesce(instance_id,json_extract(payload,'$.instance_id'))=? and type in('enemy_cast_begin','order','kick_unassigned') order by t,id",(i,))]
    orders=defaultdict(list)
    for t,y,p in rows:
        if y=='order' and p.get('kind')=='kick': orders[p['order_id']].append((t,p))
    hits=[(t,U.get(x)) for t,x in q.execute("select t,source from damage_taken where instance_id=? and spell=1241214",(i,))]
    begins=[(t,c) for t,y,c in rows if y=='enemy_cast_begin']
    for t,c in begins:
        if c['spell']!=1241214 or not any(h[1]==c['caster_guid'] and t+c['cast_ms']-100<=h[0]<=t+c['cast_ms']+2200 for h in hits): continue
        un=[(a,p) for a,y,p in rows if y=='kick_unassigned' and p['cast_id']==c['cast_id']]
        if not un: continue
        a,p=un[0]; why=dict(w.split(':',1) for w in p['why'].split(','))
        held=[b for b,r in why.items() if r=='conflict']
        if not held: continue
        line=[];res='none'
        for b in held:
            op=[(o,[x for x in l if x[0]<=a+20][-1][1],l[0][0]) for o,l in orders.items() if l[0][1]['bot']==b and any(x[0]<=a+20 for x in l)]
            op=[(o,x,t0) for o,x,t0 in op if x['state'] in('issued','accepted')]
            if not op: line.append(f"{b[:6]}: held, no order"); continue
            for o,x,t0 in op:
                first=orders[o][0][1]['due_in_ms']+t0
                over=a-first
                nxt=[tt for tt,cc in begins if cc['caster_guid']==x['caster_guid'] and cc['spell']==x['spell'] and tt>a-50]
                kind='heal' if x['spell']==HEAL else 'bolt'
                r='open' if x['cast_id'] else 'overdue' if over>500 else 'kind' if kind=='bolt' else 'cover?'
                line.append(f"{b[:6]}: {kind} {'open' if x['cast_id'] else 'expected'} cost {x['cost']:.2f} first due {-over/1000:.1f}s begins {('%.1fs'%((nxt[0]-a)/1000)) if nxt else 'never'} -> {r}")
                if r in('overdue','kind') and res!='kind': res=r
        R[res]+=1
        print(i,round((t-s)/1000,1),'rule:',res,'|',' ; '.join(line))
print(R)
