# one.py DB KEY FROM TO NAMEPREFIX : tombs near the member, their health, who strikes, orders
import sqlite3,json,sys,math,collections
db,key,a,b,who=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); R=q.execute("select max(run_id) from keystone_run").fetchone()[0]
un={i:(e,n,l) for i,e,n,l in q.execute("select id,entry,name,low from unit")}
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
    mem={g:(n,ro) for g,n,ro in q.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}
    if not next(iter(mem.values()))[0].endswith(key): continue
    lo,hi=s+a*1000,s+b*1000; W=[g for g in mem if mem[g][0].startswith(who)][0]
    P={}
    for t,g,x,y,hp,mh,tg in q.execute("select t,guid,x,y,hp,max_hp,target from member_sample where run_id=? and instance_id=? and t between ? and ? order by t",(R,i,lo,hi)): P.setdefault(t//2000,{})[g]=(x,y,hp/mh,tg)
    C={}
    for t,u,x,y,hp,mh in q.execute("select t,unit,x,y,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(R,i,lo,hi)):
        if un[u][0]==246591 and hp: C.setdefault(t//2000,{})[u]=(x,y,hp/mh)
    H=collections.defaultdict(collections.Counter)
    for t,g,u,am in q.execute("select t,guid,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?",(R,i,lo,hi)):
        if un.get(u,(0,))[0]==246591: H[t//2000,u][mem.get(g,("pet",))[0][:4]]+=am or 0
    for k in sorted(P):
        if W not in P[k]: continue
        x,y,h,_=P[k][W]
        near=[f"tomb{un[u][2]} {math.hypot(c[0]-x,c[1]-y)/100:.1f}y {100*c[2]:.0f}% hit {dict((n,round(v/1e3)) for n,v in H[k,u].items())}" for u,c in C.get(k,{}).items() if math.hypot(c[0]-x,c[1]-y)<400]
        print(round((k*2000-s)/1000),f"hp {100*h:.0f}%",{mem[g][0][:4]:(un.get(v[3],(0,'-'))[1][:9],round(math.hypot(v[0]-x,v[1]-y)/100)) for g,v in P[k].items()},near)
    for t,p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"target_entry\":246591%' and t between ? and ? order by t",(R,i,lo,hi)):
        d=json.loads(p); print(round((t-s)/1000,1),d.get('bot'),d.get('state'),d.get('reason'),d.get('target_guid'),d.get('order_id'),{k:v for k,v in d.items() if k in ('stop','until','role','spell','why','close_reason')})
