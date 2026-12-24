import sqlite3,sys
db=sys.argv[1]; run=int(sys.argv[2]) if len(sys.argv)>2 else 4
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*a:c.execute(s,a).fetchall()
nm=dict(q("select guid,name from bot")); un=dict(q("select id,name from unit"))
for inst,s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party",run):
    L={}
    for t,u,a in q("select t,target,amount from damage_done where run_id=? and instance_id=? and t<? order by t",run,inst,s0+330000):
        t=(t-s0)/1000; o=L.get(u,[t,t,0]); o[1]=t; o[2]+=a; L[u]=o
    s=[v for u,v in L.items() if un[u]=="Spirit of Hunger" and v[0]>90]
    if not s: continue
    h=min(v[0] for v in s); print("== inst",inst,f"h0 {h:.0f}")
    print("   "+"; ".join(f"{un[u]} {v[0]-h:.0f}..{v[1]-h:.0f} {v[2]/1e6:.1f}M" for u,v in sorted(L.items(),key=lambda x:x[1][0]) if v[1]>h-20 and v[0]<h+80 and v[2]>2e5))
