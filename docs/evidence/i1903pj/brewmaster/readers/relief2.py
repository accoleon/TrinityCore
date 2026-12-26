import sqlite3,bisect,statistics as S,collections as C
d=sqlite3.connect('oth.sqlite'); RR=C.defaultdict(list)
for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run").fetchall():
    for g,sp in d.execute("select guid,spec from keystone_member where keystone_run=? and role='tank'",(ki,)).fetchall():
        us=[x[0] for x in d.execute('select id from unit where low=? and entry=0',(g,))]
        hp=d.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and instance_id=? order by t',(ru,g,inst)).fetchall(); T=[x[0] for x in hp]
        ks=sorted(t for t, in d.execute('select t from damage_taken where run_id=? and guid=? and killed=1',(ru,g)))
        for t,now,rl,due,sg,hr,la,sw in d.execute(f"select t,now_pct/1e3,rate_loss_pct/1e3,due_pct/1e3,stagger_pct/1e3,heal_rate_pct_per_sec/1e3,look_ahead_ms,swings/1e3 from heal_projection where run_id=? and instance_id=? and member in({','.join(map(str,us))})",(ru,inst)):
            if sw<5 or la==0: continue
            i=bisect.bisect_left(T,t); j=bisect.bisect_left(T,t+4000); v=[x[1] for x in hp[i:j]]
            if not v: continue
            k=bisect.bisect_left(ks,t); dead=k<len(ks) and ks[k]<=t+4000; f=4000/la
            RR[sp].append((now,rl*f,due*f,sg*f,hr,0 if dead else min(v),0 if dead else v[-1],dead))
L=lambda r:max(r[3],min(r[1],r[2]))
for sp,R in RR.items():
    print('spec',sp,'rows',len(R),'deaths in 4s',sum(r[7] for r in R),'min<35',sum(r[5]<35 for r in R),'heal rate median',round(S.median(r[4] for r in R)),'p90',round(sorted(r[4] for r in R)[int(.9*len(R))]))
    for c,u in((12,35),(20,35),(20,50),(25,50),(16,45)):
        ah=lambda r:r[0]-L(r)+4*min(r[4],c); n=[r for r in R if ah(r)<u]
        print('  cap',c,'under',u,f"asked {len(n)/len(R):.3f} right {sum(r[5]<35 for r in n)/max(1,len(n)):.2f} found {sum(ah(r)<u for r in R if r[5]<35)/max(1,sum(r[5]<35 for r in R)):.2f} deaths {sum(ah(r)<u for r in R if r[7])}/{sum(r[7] for r in R)} err {S.median(ah(r)-r[6] for r in R):.0f}")
