import sqlite3,collections,statistics as st,sys,json,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=q.execute("select max(run_id) from keystone_run").fetchone()[0]
un={i:(e,l) for i,e,l in q.execute("select id,entry,low from unit")}
out=collections.defaultdict(list)
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
    mem={g:(n,ro) for g,n,ro in q.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}
    dl={n for n,ro in mem.values() if ro not in('tank','healer')}
    first={}; 
    for t,u,x,y,hp in q.execute("select t,unit,x,y,hp from creature_sample where run_id=? and instance_id=? order by t",(R,i)):
        if un[u][0]==246591:
            f=first.setdefault(u,[t,x,y,t]); f[3]=t
    od=collections.defaultdict(dict)
    for t,p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"target_entry\":246591%' order by t",(R,i)):
        d=json.loads(p); o=od[d['target_guid']].setdefault(d['order_id'],[d['bot'],None,None])
        if d['state'] in('accepted',) and o[1] is None: o[1]=t
        if d['state'] in('landed','missed','closed','refused','expired','cancelled') : o[2]=t
    for u,(t,x,y,e) in first.items():
        best=None
        for g,(n,ro) in mem.items():
            r=q.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(R,g,t-1000,t+1000,t)).fetchone()
            if r: 
                d=math.hypot(r[0]-x,r[1]-y)
                if best is None or d<best[0]: best=(d,ro)
        if not best or best[0]>150: continue
        O=[o for o in od.get(un[u][1],{}).values() if o[1] and o[0] in dl]
        out[best[1]].append(((e-t)/1000,len({o[0] for o in O}),sum(((o[2] or e)-o[1])/1000 for o in O)))
for ro,X in out.items():
    print(ro,"tombs",len(X),"stood s median",round(st.median(a for a,_,_ in X),1),"p90",round(sorted(a for a,_,_ in X)[int(.9*len(X))],1),"dealers sent",dict(sorted(collections.Counter(b for _,b,_ in X).items())),"dealer seconds a tomb",round(st.mean(c for _,_,c in X),1))
