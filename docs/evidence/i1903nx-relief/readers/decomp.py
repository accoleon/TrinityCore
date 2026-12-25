"""Moments with 5+ swingers at the tank: the heal_projection terms beside the real loss over the row's own look-ahead."""
import sqlite3,sys,statistics as st,collections,bisect
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); R=collections.defaultdict(list)
cols='rate_loss_pct,due_pct,melee_pct,arriving_pct,periodic_pct,cast_pct,sure_pct,own_shield_pct,own_heal_pct,stagger_pct,health_share,health_share_other,hits_scale,heal_rate_pct_per_sec'.split(',')
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
    M=[r[0] for r in c.execute('select guid from keystone_member where keystone_run=?',(k,))]
    g,sp=c.execute("select guid,spec from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    D=c.execute('select t,health_removed,max_hp,source,spell,original,absorbed,damage,outcome from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(run,g,s,s+310000)).fetchall(); T=[d[0] for d in D]
    U=[r[0] for r in c.execute('select id from unit where low=?',(g,))]; last=0
    for r in c.execute("select t,now_pct,loss_pct,look_ahead_ms,%s from heal_projection where run_id=? and guid in (%s) and member in (%s) and t between ? and ? order by t"%(','.join(cols),','.join(map(str,M)),','.join(map(str,U))),(run,s,s+260000)):
        t,now,loss,la=r[:4]
        if t-last<1000 or not la: continue
        last=t; a,b=bisect.bisect(T,t-2000),bisect.bisect(T,t)
        if len({d[3] for d in D[a:b] if d[4] in(None,0,1)})<5: continue
        z=D[b:bisect.bisect(T,t+la)]; mx=D[b-1][2] or 1
        real=sum(100*(d[1] or 0)/mx for d in z); absd=sum(100*(d[6] or 0)/mx for d in z); mel=sum(100*(d[1] or 0)/mx for d in z if d[4] in(None,0,1))
        R[sp].append((loss/1000,real,absd,mel,now/1000)+tuple((x or 0)/1000 for x in r[4:]))
for sp,v in R.items():
    v=[x for x in v]; v.sort(key=lambda x:-x[0]); 
    for name,q in(('top 10 %',v[:max(1,len(v)//10)]),('rest',v[len(v)//10:])):
        print(sp,name,'n',len(q),'loss %.0f real %.0f absorbed %.0f realmelee %.0f now %.0f'%tuple(st.mean(x[j] for x in q) for j in range(5)),'larger is rate: %d'%sum(x[5]>=x[6] for x in q)); print('    ',', '.join('%s %.2f'%(n,st.mean(x[5+j] for x in q)) for j,n in enumerate(cols)))
