import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pj/tree/docs/evidence/i1903or/readers')
from lib import *
import sqlite3,collections as C,statistics as S
from math import comb
BIG={'Spirit of Hunger':1,'Earthwhisper Tender':1,'Keen-Eyed Striker':3,'Thornclaw Gatherer':7,'Territorial Matriarch':1}
r=mc.resolve_ref('24460440',cache); act,_=r.master(); an=lambda i:(lambda v:v.get('name') if isinstance(v,dict) else v)(act.get(i)) or str(i)
L=C.Counter(); MH={}; T=C.Counter()
for e in r.events('DamageDone','Friendlies',check=False):
    t=r.fs(e['timestamp'])-8.8; n=an(e.get('targetID'))
    if t<100: L[n]+=e.get('amount',0)/1e6; T[min(int(max(t,0)//20),4)]+=e.get('amount',0)/1e6
    if e.get('maxHitPoints') and e.get('resourceActor')==2: MH[n]=e['maxHitPoints']/1e6
print('LOG to 100 s, M:',{k:round(L[k],1) for k in L if L[k]>1},'by 20 s',[round(T[i]) for i in range(5)],'max health',{k:round(v,1) for k,v in MH.items() if k in BIG})
for db in('pc','pj'):
    d=sqlite3.connect(db+'.sqlite'); A=[];Q=[];HP=C.defaultdict(list);mx={}
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        c=C.Counter();q=C.Counter()
        for t,n,a in d.execute("select t,(select name from unit where id=target),amount from damage_done where run_id=? and instance_id=? and t between ? and ?",(ru,inst,st,st+100000)): c[n]+=(a or 0)/1e6; q[min((t-st)//20000,4)]+=(a or 0)/1e6
        A.append(c);Q.append(q)
        for u,n in d.execute("select distinct c.unit,u.name from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=?",(ru,inst)):
            if n in BIG:
                x=d.execute('select hp,max_hp from creature_sample where unit=? and instance_id=? and run_id=? and t<=? order by t desc limit 1',(u,inst,ru,st+100000)).fetchone()
                if x: HP[n].append(100*x[0]/x[1]); mx[n]=x[1]/1e6
    print(db,'to 100 s, M:',{k:round(S.mean(c[k] for c in A),1) for k in L if L[k]>1},'by 20 s',[round(S.mean(q[i] for q in Q)) for i in range(5)],'max health',{k:round(v,1) for k,v in mx.items()},'health left % at 100 s',{k:round(S.mean(v)) for k,v in HP.items()})
def F(a,n,b,m): N=n+m;K=a+b; return sum(comb(K,i)*comb(N-K,n-i) for i in range(a,min(n,K)+1))/comb(N,n)
print('one-sided Fisher: 130 s 7/12 vs 17/30',round(F(7,12,17,30),2),'| 102 s 10/12 vs 19/30',round(F(10,12,19,30),2),'| 95 s 12/12 vs 20/30',round(F(12,12,20,30),3))
