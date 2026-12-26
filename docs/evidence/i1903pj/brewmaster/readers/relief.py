import sqlite3,bisect,statistics as S,itertools
R=[]
for db in('oq','or','pc'):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        us=[x[0] for x in d.execute('select id from unit where low=? and entry=0',(g,))]
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1',(ru,g)).fetchone()[0]
        hp=d.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(ru,g,st+30000,st+140000)).fetchall(); T=[x[0] for x in hp]
        for t,now,rl,due,sg,hr,la in d.execute(f"select t,now_pct/1e3,rate_loss_pct/1e3,due_pct/1e3,stagger_pct/1e3,heal_rate_pct_per_sec/1e3,look_ahead_ms from heal_projection where run_id=? and member in({','.join(map(str,us))}) and t between ? and ?",(ru,st+36000,st+130000)):
            if k and t>=k: continue
            i=bisect.bisect_left(T,t); j=bisect.bisect_left(T,t+4000)
            v=[x[1] for x in hp[i:j]]
            if k and k<=t+4000: v.append(0)
            if not v: continue
            f=4000/la; R.append((now,rl*f,due*f,sg*f,hr,min(v),v[-1],bool(k and k<=t+4000)))
print(len(R),'look-ahead',la,'rows; died within 4s',sum(r[7] for r in R),'min<35',sum(r[5]<35 for r in R), 'min<20',sum(r[5]<20 for r in R))
def ev(name,ah):
    for u in(35,20,10):
        n=[r for r in R if ah(r)<u]; b=[r for r in R if r[5]<35]; dd=[r for r in R if r[7]]
        if u==35: print(f"{name:38}",end='')
        print(f" <{u}: asked {len(n)/len(R):.2f} right {sum(r[5]<35 for r in n)/max(1,len(n)):.2f} found {sum(ah(r)<u for r in b)/len(b):.2f} deaths {sum(ah(r)<u for r in dd)}/{len(dd)} |",end='')
    e=[ah(r)-r[6] for r in R]; print(f" err med {S.median(e):.0f} mad {S.median(abs(x-S.median(e)) for x in e):.0f}")
L=lambda r:max(r[3],min(r[1],r[2]))
for c in(12,20,25,30,40,99): ev(f'loss now, heal cap {c}',lambda r:r[0]-L(r)+4*min(r[4],c))
for a in(.5,.6,.7,.8): ev(f'loss now, heal*{a}',lambda r:r[0]-L(r)+4*r[4]*a)
for a in(.6,.8,1): ev(f'rate loss, heal*{a}',lambda r:r[0]-max(r[3],r[1])+4*r[4]*a)
ev('now only',lambda r:r[0])
for h in(40,50,60,70,80,101):
    s=[r for r in R if h-15<=r[0]<h]
    print('now',h-15,h,'n',len(s),'died4s',sum(r[7] for r in s),'min<35',sum(r[5]<35 for r in s), 'heal med',round(S.median(r[4] for r in s)),'loss med',round(S.median(L(r) for r in s)/4))
print('=== heal cap / under')
for c in(12,16,20,25,30):
  for u in(30,35,40,45,50,55):
    ah=lambda r:r[0]-L(r)+4*min(r[4],c)
    n=[r for r in R if ah(r)<u]; b=[r for r in R if r[5]<35]; dd=[r for r in R if r[7]]
    print(c,u,f"asked {len(n)/len(R):.2f} right {sum(r[5]<35 for r in n)/max(1,len(n)):.2f} found {sum(ah(r)<u for r in b)/len(b):.2f} deaths {sum(ah(r)<u for r in dd)}/{len(dd)} asked at 85+ health {sum(r[0]>=85 for r in n)/len(n):.2f}")
