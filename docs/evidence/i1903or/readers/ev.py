import sqlite3,json,statistics as S,collections as C,pickle
D=pickle.load(open('logs.pkl','rb'))
for i,d in D.items():
    print('log',i,'mana % of the paladin at 40/60/90/130 s',[next((round(100*x['mana']) for x in reversed(d['rows']) if x['mana'] and x['t']<=t),None) for t in(40,60,90,130)])
def manas(db):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; out=[]
    for ki,inst,st,ro in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
        h=d.execute('select guid from keystone_member where keystone_run=? and spec=65',(ki,)).fetchone()
        if not h: continue
        r=[]
        for t in(40,60,90,130):
            m=d.execute("select json_extract(payload,'$.power_before') from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? and json_extract(payload,'$.power_before')>1000 order by t desc limit 1",(run,h[0],st+(t-20)*1000,st+t*1000)).fetchone(); r.append(round(m[0]/2500) if m else None)
        out.append((ro[-8:],inst,r))
    return out
for n,db in(('oq','../oq.sqlite'),('or','or.sqlite')): 
    m=manas(db); print(n,m); print('   median at 90, 130 s',[S.median(x[2][k] for x in m if x[0]=='24460440' and x[2][k] is not None) for k in(2,3)])
for n,db in(('oq','../oq.sqlite'),('or','or.sqlite')):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; un=dict(d.execute('select id,name from unit')); sp={a:b for a,b in d.execute('select name,spec from keystone_member')}
    b=C.defaultdict(lambda:[0,0,0])
    for ta,am,ef in d.execute("select target,amount,effective from heal_done where spell=53652 and run_id=? and guid in(select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.route='log-24460440')",(run,run)): x=b[sp.get(un.get(ta))]; x[0]+=1; x[1]+=ef; x[2]+=am
    print(n,'beacon heals by bearer: n, overheal',{k:(v[0],round(1-v[1]/v[2],2)) for k,v in b.items()}); tot=[sum(v[k] for v in b.values()) for k in(1,2)]; print('   all',round(1-tot[0]/tot[1],2))
    print(n,'Lay on Hands',[(am,mx) for am,mx in d.execute('select amount,(select max_hp from member_sample s where s.guid=h.guid and s.run_id=h.run_id order by abs(s.t-h.t) limit 1) from heal_done h where spell=633 and run_id=?',(run,))][:12])
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        tk=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]; dead=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,tk,st,st+130000)).fetchone()[0]
        T=[(t,h+(a or 0)) for t,h,a in d.execute('select t,health_removed,absorbed from damage_taken where run_id=? and guid=? and spell=124255 and t between ? and ?',(run,tk,st+40000,dead or st+130000))]
        print('   ',inst,'tank dead',dead and round((dead-st)/1000),'largest Stagger tick k',round(max(x[1] for x in T)/1000),'in the last 3 s',dead and round(max([x[1] for x in T if x[0]>dead-3000] or [0])/1000))
