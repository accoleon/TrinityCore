"""The scene's images against the logs: images_scene.py DB RUN [SERVER_LOG]: presses, images, how long they strike, their hit, and what the reduction took."""
import sqlite3,sys,re,collections,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
N=dict(c.execute('select guid,name from bot'))
P=collections.defaultdict(list); E=collections.defaultdict(list)
for t,g,w,s in c.execute("select t,guid,what,spell from member_aura where run_id=? and spell in (55342,1309793) order by t",(run,)):
    if s==55342 and w==0: P[g].append(t)
    if s==1309793: E[g].append((t,w))
for g,ts in P.items():
    H=[(t,a) for t,a in c.execute("select t,amount from damage_done where run_id=? and guid=? and spell=59638 order by t",(run,g))]
    for t in ts:
        h=[(x-t,a) for x,a in H if 0<=x-t<=20000]; low=st.median([a for _,a in h]) if h else 0
        amp=[x for x,w in E[g] if w!=0 and x>t]
        print(N[g],'press',t,'strikes',len(h),'first',h[0][0]/1e3 if h else None,'last',h[-1][0]/1e3 if h else None,'plain hit',(lambda v: round(st.mean(v),1) if v else None)([a for _,a in h if a<1.5*low]),'Amplified Refraction stood',(amp[0]-t)/1e3 if amp else None)
    q=c.execute("select count(*),sum(damage+absorbed) from damage_taken where run_id=? and guid=? and spell=1309786",(run,g)).fetchone(); o=c.execute("select sum(damage+absorbed) from damage_taken where run_id=? and guid=? and spell!=1309786",(run,g)).fetchone()
    print('  ',N[g],'refraction ticks',q[0],'share of the damage taken',round((q[1] or 0)/max(1,(q[1] or 0)+(o[0] or 0)),3))
