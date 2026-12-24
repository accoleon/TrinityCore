import sqlite3,sys,json,math,collections,statistics as st
db=sys.argv[1]; run=int(sys.argv[2]) if len(sys.argv)>2 else 4
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*x:c.execute(s,x).fetchall()
nm=dict(q("select guid,name from bot")); un=dict(q("select id,name from unit"))
for inst,s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party",run):
    H=q("select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in (select id from unit where name='Spirit of Hunger')",run,inst,s0+90000)[0][0]
    if not H: continue
    h=(H-s0)/1000
    mem=[g for g,in q("select distinct guid from member_sample where run_id=? and instance_id=?",run,inst)]
    C=collections.defaultdict(list)
    for t,u,x,y,hp in q("select t,unit,x/100.0,y/100.0,hp from creature_sample where run_id=? and instance_id=? and t between ? and ? and hp>0",run,inst,H-20000,H+45000): C[(t-s0)//1000].append((u,x,y))
    fought={u for u,in q("select distinct target from damage_done where run_id=? and instance_id=? and t between ? and ?",run,inst,H-15000,H+45000)}
    M=collections.defaultdict(dict); fl={}
    for t,g,x,y,sp in q("select t,guid,x/100.0,y/100.0,spell from member_sample where run_id=? and instance_id=? and t between ? and ?",run,inst,H-20000,H+45000): M[g][(t-s0)//1000]=(x,y,sp)
    print(f"== {nm[mem[0]][-2:]} h0 {h:.0f}  (per 2 s from h0-8 to h0+30: yards to the centre of the pack = median fought creature; creatures within 10 yd of the tank / alive)")
    tank=[g for g in mem if nm[g].startswith("Kedrel")][0]; row=[]; cen={}
    for s in range(int(h)-8,int(h)+31,2):
        cr=[(x,y) for u,x,y in C.get(s,[]) if u in fought]; T=M[tank].get(s)
        if cr and T:
            near=[p for p in cr if math.dist(p,T[:2])<=12]; cen[s]=(st.median(p[0] for p in cr),st.median(p[1] for p in cr)); row.append(f"{len(near)}/{len(cr)}")
        else: row.append("-")
    print("   pack    "+" ".join(x.rjust(5) for x in row))
    for g in sorted(mem,key=lambda g:nm[g]):
        r=[]
        for s in range(int(h)-8,int(h)+31,2):
            p=M[g].get(s); r.append(f"{math.dist(p[:2],cen[s]):.0f}" if p and s in cen else "-")
        n=q("select count(*) from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",run,g,H+5000,H+25000)[0][0]
        print("   "+nm[g][:7]+" "+" ".join(x.rjust(5) for x in r),f" casts +5..+25: {n}")
