import sqlite3,sys,collections,bisect,math,json,os
db=sys.argv[1]; run=int(sys.argv[2]) if len(sys.argv)>2 else 4
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*a:c.execute(s,a).fetchall()
nm=dict(q("select guid,name from bot")); un={i:(n,e) for i,n,e in q("select id,name,entry from unit")}
CD={31884:"AvWr",55233:"VampB",49028:"DRW",121471:"ShBl",185313:"ShDa",107574:"Avat",446035:"Blst",227847:"Blst",191634:"Stmk",114050:"Asce",167105:"CSm",262161:"Warb",432459:"Bulw",280719:"SecT"}
ks=q("select instance_id,started_ms from keystone_run where run_id=? order by party",run)
out=[]
for inst,s0 in ks:
    mem=[g for g,in q("select distinct guid from member_sample where run_id=? and instance_id=?",run,inst)]
    tank=[g for g in mem if nm[g].startswith("Kedrel")][0]
    D=[((t-s0)/1000,g,u,a) for t,g,u,a in q("select t,guid,target,amount from damage_done where run_id=? and instance_id=? and t<? order by t",run,inst,s0+330000)]
    if not D: continue
    sp=[d for d in D if un.get(d[2],("",0))[0]=="Spirit of Hunger" and d[0]>90]
    if not sp: print(nm[tank],"no spirit"); continue
    h0=sp[0][0]; h1=sp[-1][0]
    P=collections.defaultdict(dict)
    for t,g,x,y,sl,hp,mh in q("select t,guid,x/100.0,y/100.0,spell,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ?",run,inst,s0+90000,s0+330000): P[g][int((t-s0)/1000)]=(x,y,sl,hp/max(mh,1))
    ch=[((t-s0)/1000,json.loads(p)) for t,p in q("select t,payload from event where run_id=? and instance_id=? and type='chain' and t between ? and ?",run,inst,s0+100000,s0+260000)]
    st=[(round(t),p.get("fighting")) for t,p in ch if p["result"]=="stand"]; co=[(round(t),p.get("result")) for t,p in ch if p["result"] in("gathered","collapsed","collapse_bound","joined","begin")]
    print(f"== {nm[tank][-2:]} inst {inst} spirit {h0:.0f}-{h1:.0f} ({h1-h0:.0f}s) stand {st} {co}")
    L={}
    for t,g,u,a in D: L[u]=(min(t,L.get(u,(t,0))[0]),t)
    row=[]
    for a in range(-20,110,10):
        row.append(f"{sum(d[3] for d in D if h0+a<=d[0]<h0+a+10)/1e7:.1f}({sum(1 for v in L.values() if v[0]<=h0+a+5<=v[1])})")
    print("  all   "," ".join(row))
    casts=q("select t,guid,payload from event where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and t between ? and ?",run,inst,s0,s0+330000)
    for g in sorted(mem,key=lambda g:nm[g]):
        r=" ".join(f"{sum(d[3] for d in D if d[1]==g and h0+a<=d[0]<h0+a+10)/1e7:.2f}" for a in range(-20,110,10))
        dist=[]
        for s in range(-24,42,3):
            k=int(h0+s); a,b=P[g].get(k),P[tank].get(k); dist.append(f"{math.dist(a[:2],b[:2]):.0f}" if a and b else "-")
        print(f"  {nm[g][:6]} dmg {r}"); print(f"         yd from -24 by 3: {' '.join(dist)}")
        cc=collections.defaultdict(list)
        for t,gg,p in casts:
            if gg==g:
                d=json.loads(p); s=d.get("spell") or d.get("spell_id")
                if s in CD: cc[CD[s]].append(round((t-s0)/1000))
        print("         cds "+" | ".join(f"{k} {' '.join(map(str,v))}" for k,v in cc.items()))
