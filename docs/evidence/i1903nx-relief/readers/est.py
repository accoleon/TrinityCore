import sqlite3,sys,statistics as st,collections,bisect,itertools
X=collections.defaultdict(list)
for f,run in(('nu.sqlite',3),('nr.sqlite',7)):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
        M=[r[0] for r in c.execute('select guid from keystone_member where keystone_run=?',(k,))]
        g,sp=c.execute("select guid,spec from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        D=c.execute('select t,health_removed,max_hp,source,spell,absorbed,staggered from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(run,g,s,s+310000)).fetchall(); T=[d[0] for d in D]
        H=c.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,s,s+310000)).fetchall(); HT=[h[0] for h in H]
        U=[r[0] for r in c.execute('select id from unit where low=?',(g,))]; last=0
        for r in c.execute("select t,now_pct,loss_pct,rate_loss_pct,due_pct,stagger_pct,heal_rate_pct_per_sec,look_ahead_ms,melee_pct,periodic_pct,cast_pct,arriving_pct from heal_projection where run_id=? and guid in (%s) and member in (%s) and t between ? and ? order by t"%(','.join(map(str,M)),','.join(map(str,U))),(run,s,s+260000)):
            t,la=r[0],r[7]
            if t-last<500 or not la: continue
            last=t; a,b=bisect.bisect(T,t-2000),bisect.bisect(T,t); a5=bisect.bisect(T,t-5000)
            if len({d[3] for d in D[a:b] if d[4] in(None,0,1)})<5: continue
            mx=D[b-1][2] or 1; f4=4000/la
            z=D[b:bisect.bisect(T,t+4000)]
            tot=lambda q,fn: sum(100*(d[1] or 0)/mx for d in q if fn(d))
            is_st=lambda d:d[4]==124255
            real=tot(z,lambda d:1); rst=tot(z,is_st)
            p5=D[a5:b]; dr=tot(p5,lambda d:not is_st(d))/5*4; pst=tot(p5,is_st)/5*4
            w=[h[1] for h in H[bisect.bisect(HT,t):bisect.bisect(HT,t+4000)]]; w10=[h[1] for h in H[bisect.bisect(HT,t):bisect.bisect(HT,t+10000)]]
            X[sp].append(dict(f=f,t=(t-s)/1000,now=r[1]/1000,heal=(r[6] or 0)/1000,cur=r[2]/1000*f4,rate=r[3]/1000*f4,ev=r[4]/1000*f4,stag=(r[5] or 0)/1000*f4,direct=dr,pst=pst,real=real,rst=rst,m4=min(w,default=100),m10=min(w10,default=100)))
E={'max(now)':lambda x:x['cur'],'min(rate,events)':lambda x:min(x['rate'],x['ev']),'mean':lambda x:(x['rate']+x['ev'])/2,'rate':lambda x:x['rate'],'stagger+direct5':lambda x:x['stag']+x['direct'],'max(stag,pst)+direct':lambda x:max(x['stag'],x['pst'])+x['direct']}
for sp,v in X.items():
    print(sp,'n',len(v),'stagger due %.1f real %.1f; low 4 s %d; low 10 s %d; dead 10 %d'%(st.mean(x['stag'] for x in v),st.mean(x['rst'] for x in v),sum(x['m4']<20 for x in v),sum(x['m10']<20 for x in v),sum(x['m10']<1 for x in v)))
    for n,fn in E.items():
        for hc,un in((25,35),(12,35),(12,50)):
            q=[x for x in v if x['now']-fn(x)+4*min(hc,max(0,x['heal']))<un]
            if q: print('   %-22s heal cap %d under %d asks %3d est %.0f real %.0f ratio %.2f | hits: low4 %d low10 %d dead10 %d'%(n,hc,un,len(q),st.mean(fn(x) for x in q),st.mean(x['real'] for x in q),sum(x['real'] for x in q)/max(1,sum(fn(x) for x in q)),sum(x['m4']<20 for x in q),sum(x['m10']<20 for x in q),sum(x['m10']<1 for x in q)))
