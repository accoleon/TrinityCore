import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pj/tree/docs/evidence/i1903or/readers')
from lib import *
import sqlite3,collections as C,statistics as S
r=mc.resolve_ref('24460440',cache); act,ab=r.master()
an=lambda i:(lambda v:v.get('name') if isinstance(v,dict) else v)(act.get(i)) or str(i)
tk=next(g for g,p in r.players().items() if p['role']=='tank')
W=[(50,60),(60,70),(70,80),(80,90),(90,100)]
def out(lab,sw,dead,seen):
    # sw: (t,src,name,landed,front)
    s=''
    for a,b in W:
        x=[q for q in sw if a<=q[0]<b]; n=len({q[1] for q in x}); by=C.Counter(q[2] for q in x)
        alive=sum(1 for u in seen if seen[u]<b and dead.get(u,1e9)>=a)
        s+=f" | {len(x)/(b-a):4.1f}/{sum(q[3] for q in x)/(b-a):3.1f} src{n:2d} al{alive:2d} bh{sum(1 for q in x if q[4]==0)/max(1,len(x)):.2f}"
    print(f'{lab:14}',s)
    return
sw=[];dead={};seen={}
fr=set(r.players())
for e in r.events('DamageTaken','Friendlies',check=False):
    t=r.fs(e['timestamp'])-8.8; u=(e.get('sourceID'),e.get('sourceInstance',1))
    if u[0] in fr or e['abilityGameID']==124255: continue
    if t>20: seen.setdefault(u,t)
    if e['abilityGameID']==1 and e.get('targetID')==tk: sw.append((t,u,an(u[0]),e.get('amount',0)+(e.get('absorbed') or 0)>0,1))
for k in('DamageDone',):
    for e in r.events(k,'Friendlies',check=False):
        t=r.fs(e['timestamp'])-8.8; u=(e.get('targetID'),e.get('targetInstance',1))
        if t<110: seen.setdefault(u,t) if t>20 else None
        if e.get('overkill') is not None and e.get('hitPoints')==0: dead[u]=t
for e in r.events('Deaths','Enemies',check=False):
    t=r.fs(e['timestamp'])-8.8; dead[(e.get('targetID'),e.get('targetInstance',1))]=t
out('LOG',sw,dead,seen)
print('  log deaths',sorted((round(t),an(u[0])) for u,t in dead.items() if t<130))
LOGSW=sw
for db in tuple(sys.argv[1:]) or ('oq','or','pc'):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440' order by instance_id").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1',(ru,g)).fetchone()[0]; k=k and (k-st)/1e3
        sw=[((t-st)/1e3,s,n,(o or 0)>0,f) for t,s,n,o,f in d.execute("select t,source,(select name from unit where id=source),original,front from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?",(ru,g,st,st+130000))]
        seen={};dead={}
        for u,b,e,by in d.execute('select unit,begin_ms,end_ms,end_by from creature_combat where run_id=? and instance_id=?',(ru,inst)):
            seen[u]=(b-st)/1e3
            if e: dead[u]=(e-st)/1e3
        out(f'{db} {inst} {"d%d"%k if k and k<130 else "alive"}',sw,dead,seen)
        if len(sys.argv)>1 and db=='pc': print('   deaths',sorted((round(t),d.execute('select name from unit where id=?',(u,)).fetchone()[0][:12]) for u,t in dead.items() if t<100))
