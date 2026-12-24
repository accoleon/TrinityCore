import sqlite3,sys,math,collections,statistics as st
db=sys.argv[1]; run=int(sys.argv[2]) if len(sys.argv)>2 else 4
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*x:c.execute(s,x).fetchall()
nm=dict(q("select guid,name from bot")); un=dict(q("select id,name from unit"))
for inst,s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party",run):
    D=[((t-s0)/1000,g,u,a) for t,g,u,a in q("select t,guid,target,amount from damage_done where run_id=? and instance_id=? and t<? order by t",run,inst,s0+330000)]
    S=[d[0] for d in D if un[d[2]]=="Spirit of Hunger" and d[0]>90]
    if not S: continue
    h=S[0]; print("== inst",inst,f"h0 {h:.0f}")
    pos={u:(x,y) for u,x,y in q("select unit,x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? group by unit",run,inst)}
    for u in sorted({d[2] for d in D if un[d[2]]=="Starvation Effigy" and h-5<d[0]<h+75},key=lambda u:min(d[0] for d in D if d[2]==u)):
        X=[d for d in D if d[2]==u]; a,b=X[0][0],X[-1][0]; tot=sum(d[3] for d in X); al=collections.Counter(); by=collections.Counter()
        for d in D:
            if a<=d[0]<=b: al[d[1]]+=d[3]
        for d in X: by[d[1]]+=d[3]
        tk=[g for g in al if nm[g].startswith("Kedrel")]; tp=q("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ?",run,tk[0],s0+a*1000,s0+b*1000) if tk else []
        ds=f"yd to tank {st.median(math.dist(pos[u],p) for p in tp):.0f}" if tp and u in pos else ""
        print(f"  effigy {a-h:.0f}..{b-h:.0f} {tot/1e6:.1f}M {ds}"," ".join(f"{nm[g][:4]} {v/tot:.2f}({v/al[g]:.2f})" for g,v in by.most_common()))
