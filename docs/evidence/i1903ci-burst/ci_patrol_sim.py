import sqlite3,math
NODES=[(4161.4,-5116.5,0),(4167.6,-5133.2,0),(4194.3,-5151.5,5.3),(4167.6,-5133.2,0),(4161.4,-5116.5,0),(4162.1,-5090.8,0),(4167.0,-5071.4,5.3),(4162.1,-5090.8,0)]
T=[];t=0
for i,n in enumerate(NODES):
    T.append((t,n[0],n[1])); 
    if n[2]: t+=n[2]; T.append((t,n[0],n[1]))
    m=NODES[(i+1)%8]; t+=math.dist(n[:2],m[:2])/2.5
LOOP=t; T.append((t,*NODES[0][:2]))
def at(s):
    s%=LOOP
    for a,b in zip(T,T[1:]):
        if a[0]<=s<=b[0]: u=(s-a[0])/max(b[0]-a[0],1e-6); return a[1]+u*(b[1]-a[1]),a[2]+u*(b[2]-a[2])
print("loop s",round(LOOP))
def near(p,s,stay,r=27.5): return any(math.dist(p,at(s+k))<=r for k in range(int(stay)+1))
for lab,run in(("lq13",4),("w3",2),("c1",4),("c2",3)):
    c=sqlite3.connect(f"file:/tmp/i1903ci/{lab}/e.sqlite?mode=ro",uri=True); q=lambda s,*x:c.execute(s,x).fetchall(); nm=dict(q("select guid,name from bot")); out=[]
    for inst,s0 in q("select instance_id,started_ms from keystone_run where run_id=?",run):
        H=q("select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in (select id from unit where name='Spirit of Hunger')",run,inst,s0+100000)[0][0]
        tank=[g for g,in q("select distinct guid from member_sample where run_id=? and instance_id=?",run,inst) if nm[g].startswith("Kedr")][0]
        for u,a,b,x,y in q("select unit,min(t),max(t),x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? and unit in (select id from unit where name='Starvation Effigy') and t between ? and ? group by unit order by 2",run,inst,H-8000,H+65000):
            tx,ty=q("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",run,tank,a+1000)[0]; d=math.dist((tx,ty),(x,y)); k=max(0,(d-3)/max(d,.1)); p=(tx+(x-tx)*k,ty+(y-ty)*k)
            # share of the patrol's phases (its phase is not archived while it does not fight) in which the step is allowed
            ph=range(0,int(LOOP),2); f=lambda stay:sum(not near(p,s,stay) for s in ph)/len(ph)
            out.append((f(80),f(12),f(8),d))
    n=len(out); print(lab,n,"effigies; tank yd",round(sum(o[3] for o in out)/n,1),"step allowed over the patrol's phases: whole fight %.2f  12 s %.2f  8 s %.2f"%tuple(sum(o[i] for o in out)/n for i in range(3)))
