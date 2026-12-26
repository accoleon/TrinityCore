import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pc/tree/docs/evidence/i1903or/readers')
from lib import *
import collections as C,sqlite3,json,statistics as S
from aut import keys
ED=list(range(30,131,10)); 
def show(n,B,sec,hp,pool):
    print(n)
    for k in sorted({x[0] for x in B},key=lambda k:-sum(B[k,i] for i in range(len(ED)-1))):
        v=[B[k,i]/max(.1,sec[i])/1e3 for i in range(len(ED)-1)]
        if max(v)>6 or k.startswith('n'): print(f'   {k:22}',' '.join(f'{x:6.0f}' if not k.startswith("n ") else f'{x*1e3:6.2f}' for x in v))
    print('   mean hp %             ',' '.join(f'{S.mean(h):6.0f}' if h else '     -' for h in hp)); print('   mean tick k           ',' '.join(f'{S.mean(h)/1e3:6.0f}' if h else '     -' for h in pool)); print('   seconds',[round(s) for s in sec])
def b(t):
    for i in range(len(ED)-1):
        if ED[i]<=t<ED[i+1]: return i
r=mc.resolve_ref('24460440',cache); act,ab=r.master(); nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
tk=next(g for g,p in r.players().items() if p['role']=='tank'); hl=next(g for g,p in r.players().items() if p['role']=='healer')
B=C.Counter(); hp=[[] for _ in ED]; po=[[] for _ in ED]
for e in r.events('DamageTaken','Friendlies',check=False):
    if e.get('targetID')!=tk: continue
    i=b(r.fs(e['timestamp'])-8.8)
    if i is None: continue
    o=e.get('amount',0)+(e.get('absorbed') or 0); a=e['abilityGameID']
    kk='swings' if a==1 else 'ticks' if a==124255 else 'other dmg'
    B[kk,i]+=o; B['health removed',i]+=e.get('amount',0)
    if a==1: B['n swings',i]+=1; B['n landed',i]+=o>0
    if a==124255: po[i].append(e.get('unmitigatedAmount') or o)
    if e.get('resourceActor')==2 and e.get('maxHitPoints'): hp[i].append(100*e['hitPoints']/e['maxHitPoints'])
for e in r.events('Healing','Friendlies',check=False):
    if e.get('targetID')!=tk: continue
    i=b(r.fs(e['timestamp'])-8.8)
    if i is None: continue
    if e['type']=='absorbed':
        B['A '+nm(e['abilityGameID'])[:18],i]+=e['amount']
    elif e['type']=='heal':
        w='healer' if e.get('sourceID')==hl else 'own'
        B[f'heal {w} eff',i]+=e.get('amount',0); B[f'heal {w} raw',i]+=e.get('amount',0)+(e.get('overheal') or 0)
show('LOG 24460440',B,[10]*len(ED),hp,po)
def ours(sel,lab):
    B=C.Counter(); hp=[[] for _ in ED]; po=[[] for _ in ED]; sec=[0]*len(ED)
    for db in DB:
        for d,inst,st,ru,g,M,k in keys(db):
            if not sel(k): continue
            end=(k-st)/1e3 if k else 130; un=d.execute('select id from unit where low=? and entry=0',(g,)).fetchall(); pal=next(x for x in M if M[x]==65)
            for i in range(len(ED)-1): sec[i]+=max(0,min(end,ED[i+1])-ED[i])
            for t,sp,o,hr,ab_ in d.execute('select t,spell,original,health_removed,absorbs from damage_taken where run_id=? and guid=? and t between ? and ?',(ru,g,st+30000,st+end*1000)):
                i=b((t-st)/1e3)
                if i is None: continue
                kk='swings' if sp==0 else 'ticks' if sp==124255 else 'other dmg'; B[kk,i]+=o or 0; B['health removed',i]+=hr or 0
                if sp==0: B['n swings',i]+=1; B['n landed',i]+=(o or 0)>0
                if sp==124255: po[i].append(o)
                for q in (ab_ or '').split(','):
                    if q: x=q.split(':'); B['A '+nm(int(x[0]))[:18],i]+=int(x[1])
            nmtk=d.execute('select name from keystone_member where guid=?',(g,)).fetchone()[0]
            for t,q,e,a in d.execute('select t,guid,effective,amount from heal_done where run_id=? and target in(select id from unit where name=?) and t between ? and ?',(ru,nmtk,st+30000,st+end*1000)):
                i=b((t-st)/1e3); w='healer' if q==pal else 'own'
                if i is not None: B[f'heal {w} eff',i]+=e or 0; B[f'heal {w} raw',i]+=a or 0
            for t,h,m in d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(ru,g,st+30000,st+end*1000)):
                i=b((t-st)/1e3); i is not None and hp[i].append(100*h/m)
    show(lab,B,sec,hp,po)
DB=['oq','or']; ours(lambda k:k,'before, dead'); ours(lambda k:not k,'before, alive'); DB=['pc']; ours(lambda k:k,'after, dead'); ours(lambda k:not k,'after, alive')
