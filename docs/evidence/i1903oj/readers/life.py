"""One member's stretch: hits, heals, casts, health, place and orders. life.py DB RUN SUFFIX SPEC FROM TO [types,comma]"""
import sys,sqlite3,json,bisect,math
db,run,suf,spec,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],int(sys.argv[4]),float(sys.argv[5]),float(sys.argv[6])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for ki,inst,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(ki,))}
    if any(n.endswith(suf) for n,_,_ in M.values()): break
g=next(g for g,(n,sp,ro) in M.items() if sp==spec); tank=next(g for g,v in M.items() if v[2]=='tank'); heal=next(g for g,v in M.items() if v[2]=='healer')
lo,hi=s+int(a*1000),s+int(b*1000); out=[]
P=lambda q:c.execute('select t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,q,lo-2000,hi)).fetchall()
W={q:P(q) for q in (g,tank,heal)}
def near(q,t):
    v=W[q]; i=min(len(v)-1,bisect.bisect_left([x[0] for x in v],t)); return v[i] if v else None
for t,src,sp,orig,rem,ab,hp,mx,oc,en in c.execute('select d.t,source,spell,original,health_removed,absorbed,hp,d.max_hp,outcome,u.name from damage_taken d left join unit u on u.id=d.source where run_id=? and d.guid=? and d.t between ? and ?',(run,g,lo,hi)): out.append((t,f'  HIT {en} {sp or "melee"} {orig/1e3:.0f}k, health -{(rem or 0)/1e3:.0f}k, absorbed {(ab or 0)/1e3:.0f}k, health {hp/1e3:.0f}/{mx/1e3:.0f}k {oc}'))
cols=[r[1] for r in c.execute('pragma table_info(heal_done)')]
tcol='target'
for r in c.execute(f"select * from heal_done where run_id=? and t between ? and ?",(run,lo,hi)):
    d=dict(zip(cols,r))
    if d.get('target') in (g,) or str(d.get('target_guid'))==str(g): out.append((d['t'],f"  heal by {M.get(d['guid'],('?',))[0]} {d['spell']} {d.get('amount',d.get('effective'))}"))
for t,q,f,ty,p in c.execute('select t,guid,feature,type,payload from event_row where run_id=? and guid in(?,?) and t between ? and ?',(run,g,heal,lo,hi)):
    who='' if q==g else 'HEALER '
    if q==g or ty in('cast','success','blow_heal'): out.append((t,f'{who}{f}.{ty} {p[:260]}'))
last=0
for t,x,y,hp,mx in W[g]:
    if t>=lo and t-last>=1000:
        last=t; T=near(tank,t); H=near(heal,t); out.append((t,f'== health {100*hp/max(mx,1):.0f}% at {x:.0f},{y:.0f}; tank {math.dist((x,y),T[1:3]):.0f} yd, healer {math.dist((x,y),H[1:3]):.0f} yd'))
for t,x in sorted(out): print(f'{(t-s)/1000:7.1f} {x}')
