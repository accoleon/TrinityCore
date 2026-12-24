"""Members farther than 40 yd from the tank between h0-6 and h0+10, and the creature the way lane names for them then (seconds per result)."""
import sqlite3,json,sys,collections,math
for a in sys.argv[1:]:
    lab,rest=a.split("=");db,run=rest.rsplit(":",1);run=int(run)
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot")); un={e:n for n,e in c.execute("select name,entry from unit")}
    print("==",lab); tot=0; far=0; secs=collections.Counter()
    for i,s0 in c.execute("select instance_id,started_ms from keystone_run where run_id=? order by party",(run,)).fetchall():
        H=c.execute("select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in (select id from unit where name='Spirit of Hunger')",(run,i,s0+100000)).fetchone()[0]
        if not H: continue
        P=collections.defaultdict(dict)
        for t,g,x,y in c.execute("select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,i,H-30000,H+12000)): P[g][(t-H)//1000]=(x,y)
        tk=[g for g in P if nm[g].startswith("Kedrel")][0]
        for g in P:
            if g==tk: continue
            ds=[math.dist(P[g][s],P[tk][s]) for s in range(-6,11) if s in P[g] and s in P[tk]]
            n=sum(d>40 for d in ds); tot+=len(ds); far+=n
            if n<5: continue
            cur=None; last=None; w=collections.Counter(); boon=0
            for t,ty,p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='way' and type='round') or (feature in('gate','boon') )) order by t",(run,g,H-30000,H+10000)):
                d=json.loads(p)
                if ty!="round": w[ty+":"+str(d.get("result",d.get("use_entry","")))]+=1; continue
                if cur: w[cur]+=(t-last)/1000
                cur=None if d["result"] in("clear","ended","walked_end") or not d["entry"] else f"{un.get(d['entry'],d['entry'])}/{d['spawn_id']}"; last=t
            if cur: w[cur]+=(H+10000-last)/1000
            for k,v in w.items(): secs[k]+=v
            print("  ",nm[g],f"{n}/{len(ds)} s far;",", ".join(f"{k} {v:.0f}" for k,v in w.most_common(4)))
    print(f"  member-seconds farther than 40 yd: {far}/{tot} = {far/tot:.2f};",secs.most_common(5))
