import sqlite3,collections,statistics as st,sys
for w in sys.argv[1:]:
    q=sqlite3.connect(f"file:{w}?mode=ro",uri=True); R=q.execute("select max(run_id) from keystone_run").fetchone()[0]; D=collections.defaultdict(list); lo=[]
    for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
        mem={g:(n,ro) for g,n,ro in q.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; T=collections.defaultdict(list)
        for t,g in q.execute("select distinct t,guid from damage_taken where run_id=? and instance_id=? and spell=1241464 and t<=? order by t",(R,i,s+420000)):
            if g in mem: T[g].append((t-s)/1000)
        for g,X in T.items():
            a=b=X[0]; iv=[]
            for t in X[1:]:
                if t-b>2.2: iv.append((a,b)); a=t
                b=t
            iv.append((a,b))
            for a,b in iv:
                D[mem[g][1] if mem[g][1] in("tank","healer") else "dps"].append(b-a+1)
                if b-a+1>7.5: lo.append((round(b-a+1,1),mem[g][0],round(a)))
    print(w,{r:("n",len(v),"median",round(st.median(v),1),"p90",round(sorted(v)[int(.9*(len(v)-1))],1),"max",round(max(v),1),">7.5",sum(x>7.5 for x in v)) for r,v in D.items()}); print("  ",sorted(lo,reverse=True))
