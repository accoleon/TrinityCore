# Replays a Purifying Brew rule on the recorded health and pool of the stands (pool and health themselves stay as recorded).
import sqlite3,json,statistics as S,random
TR=[];REC=[]
for db in('oq','or','pc'):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1',(ru,g)).fetchone()[0] or st+130000
        end=min(k,st+130000)
        # health after every hit and heal is finer than the samples
        ev=[(t,'h',100*h/m) for t,h,m in d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(ru,g,st+44000,end))]
        ev+=[(t,'h',100*h/m) for t,h,m in d.execute('select t,hp,max_hp from damage_taken where run_id=? and guid=? and max_hp>0 and t between ? and ?',(ru,g,st+44000,end))]
        ev+=[(t,'p',100*20*o/1.289e6) for t,o in d.execute('select t,original from damage_taken where run_id=? and guid=? and spell=124255 and t between ? and ?',(ru,g,st+44000,end))]
        ev.sort(); TR.append(ev)
        cs=[t for t, in d.execute("select t from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ? order by t",(ru,g,st+44000,end))]
        REC.append((len(cs),(end-st-44000)/1e3))
print('recorded casts per min',round(60*sum(a for a,b in REC)/sum(b for a,b in REC),1), 'sec share health<=75',)
def sim(rule,R=6.5):
    n=0;hh=[];pp=[];cap=0;tot=0;val=0
    for ev in TR:
        ch=2.0;last=0;h=100;p=0;pt=ev[0][0]
        cs=0
        for t,k,v in ev:
            dt=(t-pt)/1e3;pt=t;tot+=dt
            if ch>=2: cap+=dt; cs+=dt
            else: cs=0
            ch=min(2,ch+dt/R)
            if k=='h': h=v
            else: p=v
            if ch>=1 and t-last>=1000 and rule(h,p,int(ch),cs,ch%1*R): ch-=1;last=t;n+=1;hh.append(h);pp.append(p);val+=.6*p+.0*0+min(100-h,.12*p)
    q=sorted(hh)
    return f"per min {60*n/tot:4.1f} health median {S.median(hh):3.0f} p25 {q[len(q)//4]:3.0f} pool {S.median(pp):4.0f} capped {cap/tot:.2f} taken off+healed a second {val/tot:.1f}"
now=lambda h,p,c,f,x:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 or h<=55)
P={'now':now}
for a in(70,75,80):
  for b in(55,65,75):
    P[f'full<={a} last<={b}']=lambda h,p,c,f,x,a=a,b=b:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 and h<=a or h<=b)
for w in(1,2,3,4,6):
    P[f'full<=75 or {w}s full, last<=65']=lambda h,p,c,f,x,w=w:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 and(h<=75 or f>=w) or h<=65)
    P[f'full<=75 or {w}s full, last<=75']=lambda h,p,c,f,x,w=w:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 and(h<=75 or f>=w) or h<=75)
for k,v in P.items(): print(f'{k:36}',sim(v),'|| R 8:',sim(v,8)[8:40])
print('---- shorter recharges')
P2={'now':now}
for b in(65,75,80): P2[f'full any last<={b}']=lambda h,p,c,f,x,b=b:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 or h<=b)
for a,b in((80,65),(80,75),(85,75),(90,75)): P2[f'full<={a} last<={b}']=P.get(f'full<={a} last<={b}') or (lambda h,p,c,f,x,a=a,b=b:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 and h<=a or h<=b))
for a,b,q in((80,65,200),(80,75,200),(75,65,250),(75,75,250),(80,75,250)): P2[f'full<={a} or pool {q}, last<={b}']=lambda h,p,c,f,x,a=a,b=b,q=q:p>=300 or p>=60 and h<=35 or p>=100 and(c>=2 and(h<=a or p>=q) or h<=b)
for w in(1,2,3): P2[f'{w}s']=P[f'full<=75 or {w}s full, last<=65']
for k,v in P2.items(): print(f'{k:36}',' || '.join(f'R{R}: '+sim(v,R)[8:].replace('health median','hp').replace('taken off+healed a second','val') for R in(4,5)))
