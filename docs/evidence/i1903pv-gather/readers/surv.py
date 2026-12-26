# Survival against the stand's time and the farthest member, over the archives; what the tank takes and is healed for from the stand on.
import subprocess,sys,re
from collections import Counter,defaultdict
import sqlite3,json,statistics as S
SP={268:'Brew',65:'HPal',62:'Arc',261:'Sub',266:'Demo'}
R=[]
for db in sys.argv[1:]:
    d=sqlite3.connect('file:'+db+'?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    nm=dict(d.execute('select id,name from unit'))
    for n,(k,inst,st) in enumerate(d.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall(),1):
        m={SP[s]:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        s=(d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()[0]-st)/1e3
        g=m['Brew']
        dead=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(rn,g,st)).fetchone()[0]; dd=(dead-st)/1e3 if dead and dead<st+130000 else None
        def taken(a,b): return (d.execute('select sum(health_removed) from damage_taken where run_id=? and guid=? and t>=? and t<?',(rn,g,st+a*1000,st+b*1000)).fetchone()[0] or 0)/1e6
        def raw(a,b): return (d.execute("select sum(original) from damage_taken where run_id=? and guid=? and kind='melee' and t>=? and t<?",(rn,g,st+a*1000,st+b*1000)).fetchone()[0] or 0)/1e6
        def heal(a,b): return (d.execute("select sum(h.effective) from heal_done h join unit u on u.id=h.target where h.run_id=? and h.guid=? and u.low=? and h.t>=? and h.t<?",(rn,m['HPal'],g,st+a*1000,st+b*1000)).fetchone()[0] or 0)/1e6
        ot=[(a,round((t-st)/1e3)) for a,h in m.items() if a!='Brew' for t, in d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(rn,h,st)) if t and t<st+130000 and (not dead or t<dead)]
        end=min(dd or 999,s+45)
        R.append((db[:2],n,s,dd,[round(taken(s+a,min(s+a+15,end))/max(1,min(15,end-s-a)),2) for a in(0,15,30) if s+a<end],[round(heal(s+a,min(s+a+15,end))/max(1,min(15,end-s-a)),2) for a in(0,15,30) if s+a<end],[round(raw(s+a,min(s+a+15,end))/max(1,min(15,end-s-a)),2) for a in(0,15,30) if s+a<end],ot))
        if db[:2]=='pv' and dd:
            c=Counter()
            for u,a,k2,x in d.execute('select source,spell,kind,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?',(rn,g,dead-6000,dead)): c[(nm.get(u,u),a,k2)]+=(x or 0)/1e6
            print(n,'tank dead %.1f, %.0f s after the stand'%(dd,dd-s),[(x,round(v,2)) for x,v in c.most_common(5)])
for r in R: print(r[0],r[1],'stood %.1f'%r[2],'dead %s'%(round(r[3],1) if r[3] else '-'),'M/s taken by 15 s',r[4],'healer',r[5],'melee raw',r[6],'others dead before',r[7])
E=[r for r in R if r[2]<40]; L=[r for r in R if r[2]>=40]
print('stand before 40 s: alive %d of %d; later: %d of %d'%(sum(not r[3] for r in E),len(E),sum(not r[3] for r in L),len(L)))
print('tank death after the stand, early',sorted(round(r[3]-r[2]) for r in E if r[3]),'late',sorted(round(r[3]-r[2]) for r in L if r[3]))
for a in(80,85,90): print('alive %d s after the stand'%a if False else '',end='')
for q in(55,65,75): print('alive %d s after the stand: early %d of %d, late %d of %d'%(q,sum(not r[3] or r[3]-r[2]>q for r in E),len(E),sum(not r[3] or r[3]-r[2]>q for r in L),len(L)))
