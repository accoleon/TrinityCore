import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pj/tree/docs/evidence/i1903or/readers')
from lib import *
import sqlite3,statistics as S
BIG={'Spirit of Hunger','Earthwhisper Tender','Keen-Eyed Striker','Thornclaw Gatherer','Territorial Matriarch'}
r=mc.resolve_ref('24460440',cache); act,_=r.master(); an=lambda i:(lambda v:v.get('name') if isinstance(v,dict) else v)(act.get(i)) or str(i)
fr=set(r.players()); D=[r.fs(e['timestamp'])-8.8 for e in r.events('Deaths','Enemies',check=False) if an(e.get('targetID')) in BIG]
def dm(lo,hi): return sum(e.get('amount',0)+(e.get('absorbed') or 0) for e in r.events('DamageDone','Friendlies',check=False) if lo<=r.fs(e['timestamp'])-8.8<hi)/(hi-lo)/1e6
print('LOG dead of the pack by 90/100/105/110 s',[sum(t<x for t in D) for x in(90,100,105,110)],'party damage M/s 40-60 60-80 80-100',[round(dm(a,b),1) for a,b in((40,60),(60,80),(80,100))])
for db in('oq','or','pc','pj'):
    d=sqlite3.connect(db+'.sqlite'); print(db)
    AL=[]
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440' order by 2").fetchall():
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); g=next(x for x in M if M[x]==268)
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(ru,g,st)).fetchone()[0]; k=k and (k-st)/1e3; AL.append(k if k and k<130 else 999)
        e=[((t-st)/1e3) for t,h,n in d.execute("select c.end_ms,c.end_hp,u.name from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.killer is not null and c.killer>0",(ru,inst)) if n in BIG]
        q=lambda a,b:round(d.execute(f"select coalesce(sum(amount),0) from damage_done where run_id=? and guid in({','.join(map(str,M))}) and t between ? and ?",(ru,st+a*1000,st+b*1000)).fetchone()[0]/(b-a)/1e6,1)
        print(' ',inst,'tank',round(k,1) if k and k<150 else 'alive','dead of the pack by 90/100/105/110',[sum(t<x for t in e) for x in(90,100,105,110)],'damage',[q(40,60),q(60,80),q(80,100)])
    print('  tank alive at 95/102/110/130:',[sum(a>x for a in AL) for x in(95,102.1,110,130)],'of',len(AL))
