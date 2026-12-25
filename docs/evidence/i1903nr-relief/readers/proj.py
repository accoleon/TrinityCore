"""The projected loss of a tank with 5 or more creatures swinging beside what it lost (health removed), in a set without the relief: how often the relief's rule
(loss scaled to 4 s, healing at most 25 %/s) would have asked, and whether the tank fell under 20 % or died in the next 4 and 10 s. python3 proj.py <archive> <run>"""
import sqlite3,sys,statistics as st,collections,bisect
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); R=collections.defaultdict(list)
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
    g,sp=c.execute("select guid,spec from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone(); M=[r[0] for r in c.execute('select guid from keystone_member where keystone_run=?',(k,))]
    D=c.execute('select t,health_removed,max_hp,source,spell from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(run,g,s,s+310000)).fetchall(); T=[d[0] for d in D]
    H=c.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,s,s+310000)).fetchall(); HT=[h[0] for h in H]
    U=[r[0] for r in c.execute('select id from unit where low=?',(g,))]
    last=0; asked=0
    for t,now,loss,rate,la in c.execute("select t,now_pct/1000.0,loss_pct/1000.0,heal_rate_pct_per_sec/1000.0,look_ahead_ms from heal_projection where run_id=? and guid in (%s) and member in (%s) and t between ? and ? order by t"%(','.join(map(str,M)),','.join(map(str,U))),(run,s,s+260000)):
        if t-last<1000 or not la: continue
        last=t; a,b=bisect.bisect(T,t-2000),bisect.bisect(T,t)
        if len({d[3] for d in D[a:b] if d[4] in(None,0,1)})<5: continue
        z=D[b:bisect.bisect(T,t+4000)]; real=sum(100*(d[1] or 0)/(d[2] or 1) for d in z); l4=loss*4000/la
        w=[h[1] for h in H[bisect.bisect(HT,t):bisect.bisect(HT,t+4000)]]; w10=[h[1] for h in H[bisect.bisect(HT,t):bisect.bisect(HT,t+10000)]]
        R[sp].append((now,l4,real,now-l4+4*max(0,min(25,rate))<35,min(w,default=100),min(w10,default=100),la))
for sp,v in R.items():
    a=[x for x in v if x[3]]; n=[x for x in v if not x[3]]
    f=lambda q:'n %d, projected 4 s median %.0f, real median %.0f, real over projected %.2f, under 20%% in 4 s %d, in 10 s %d, dead in 10 s %d'%(len(q),st.median(x[1] for x in q),st.median(x[2] for x in q),sum(x[2] for x in q)/max(1,sum(x[1] for x in q)),sum(x[4]<20 for x in q),sum(x[5]<20 for x in q),sum(x[5]<1 for x in q)) if q else '-'
    print(sp,'look ahead ms',collections.Counter(x[6] for x in v).most_common(3)); print('   asks    ',f(a)); print('   does not',f(n))
