# every tomb that stood over 6 s: whom it held, who struck it, what the party's dealers struck meanwhile and the target orders on it. usage: longtombs.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for i,st,kr in d.execute("select instance_id,started_ms,id from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(s,r) for g,s,r in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}
    for u,a in d.execute("select c.unit,min(c.t) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by c.unit",(run,i)).fetchall():
        z=d.execute("select max(t) from damage_done where target=?",(u,)).fetchone()[0] or d.execute("select max(t) from creature_sample where unit=?",(u,)).fetchone()[0]
        if z-a<6000: continue
        x,y,h=d.execute("select x,y,max_hp from creature_sample where unit=? order by t limit 1",(u,)).fetchone()
        P={g:d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,a)).fetchone() for g in M}; P={g:p for g,p in P.items() if p}
        dist=lambda g:((P[g][0]-x)**2+(P[g][1]-y)**2)**.5/100
        who=min(P,key=dist); t=[g for g in M if M[g][1]=='tank'][0]
        by=C.Counter(); 
        for g,am in d.execute("select guid,sum(amount) from damage_done where target=? group by guid",(u,)): by[g]+=am
        o=C.Counter()
        for g,n,am in d.execute("select dd.guid,u.name,sum(dd.amount) from damage_done dd join unit u on u.id=dd.target where dd.run_id=? and dd.instance_id=? and dd.t between ? and ? group by 1,2",(run,i,a,z)): o[(g,n)]+=am
        print(f"{i} {(a-st)/1000:.0f} +{(z-a)/1000:.1f}s holds {M[who]} {dist(t):.0f} yd from tank hp {h//1000}k | on it",{M[g][0]:round(v/h*100) for g,v in by.items() if g in M},'| others at',{M[g][0]:round(dist(g)) for g in P if g!=who},'| all dealt M',{f"{M[g][0]} {n[:12]}":round(v/1e6,1) for (g,n),v in o.most_common(7) if g in M})
