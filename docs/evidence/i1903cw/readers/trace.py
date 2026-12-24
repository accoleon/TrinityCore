import sqlite3,sys,json
db,kid,a,b,step=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5])
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
run=q.execute("select max(run_id) from member_sample").fetchone()[0]
i,s=q.execute("select instance_id,started_ms from keystone_run where run_id=? and id=?",(run,kid)).fetchone()
m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
N={250:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}
for sec in range(a,b,step):
    o=[]
    for g,sp in sorted(m.items(),key=lambda k:list(N).index(k[1])):
        r=q.execute("select x,y,hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,s+sec*1000)).fetchone()
        o.append(f"{N[sp]} {r[0]/100:.0f},{r[1]/100:.0f}{'' if r[2]>0 else ' DEAD'}")
    n=q.execute("select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms<? and coalesce(end_ms,9e18)>?",(run,i,s+sec*1000,s+sec*1000)).fetchone()[0]
    print(sec,"fight",n,"|"," | ".join(o))
last={}
for t,ty,g,p in q.execute("select e.t,e.type,e.guid,e.payload from event_row e where run_id=? and instance_id=? and t between ? and ? and type in('member_way','chain','way','errand','gate_errand','gather','patrol_pass','chain_wait') order by t",(run,i,s+a*1000,s+b*1000)):
    e=json.loads(p); k=(ty,g,e.get("result"),e.get("what"),e.get("why"))
    if last.get(k,-9e9)>t-4000: continue
    last[k]=t
    print(round((t-s)/1000,1),ty,N.get(m.get(g),g),{x:(round(v) if isinstance(v,float) else v) for x,v in e.items() if x not in("group","instance_id","map","entry") and v not in(-1,"",0)} if len(p)<900 else p[:300])
