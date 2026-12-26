from lib import *
import collections as C,statistics as S,sqlite3,pickle,bisect
SP={19750:'FoL',82326:'HL',85673:'WoG',20473:'HS',25914:'HS',633:'LoH',53652:'BoL'}
D=pickle.load(open('logs.pkl','rb'))
def hasf(A,g,a,t):
    s=False
    for x,ty,k in A.get((g,a),()):
        if x>t-0.0: break
        s='remove' not in ty or 'stack' in ty
    return s
def rep(tag,E):
    for s in('FoL','HL','WoG','HS','LoH'):
        q=[e for e in E if e[0]==s]
        if not q: continue
        nc=[e[1] for e in q if not e[2]]; cr=[e[1] for e in q if e[2]]
        print(f'  {tag} {s} n {len(q)} crit {len(cr)/len(q):.2f} noncrit med {S.median(nc)/1e3 if nc else 0:.0f} crit med {S.median(cr)/1e3 if cr else 0:.0f}',end=' | ')
        for f,nm in((3,'AW'),(4,'beacon'),(5,'low<50')):
            for v in(0,1):
                z=[e for e in q if bool(e[f])==bool(v) and not e[3 if f!=3 else 4]]; n2=[e[1] for e in z if not e[2]]
                print(f'{nm}{v}: n{len(z)} cr{sum(e[2] for e in z)/max(1,len(z)):.2f} nc{(S.median(n2)/1e3 if n2 else 0):.0f}',end=' ')
        print()
for i,d in D.items():
    r=mc.resolve_ref(i,cache); hp=d['hp']; E=[]; sps=[]; mx=None; vs=[]
    for e in r.events('Healing','Friendlies',check=False):
        s=SP.get(e['abilityGameID'])
        if e.get('sourceID')!=hp or e['type']!='heal' or not s: continue
        t=r.fs(e['timestamp']); g=e['targetID']; raw=e.get('amount',0)+e.get('overheal',0)+(e.get('absorbed',0) or 0)
        E.append((s,raw,e.get('hitType')==2,hasf(d['A'],hp,31884,t),any(hasf(d['A'],g,b,t) for b in(53563,156910,1244893)),e.get('maxHitPoints') and (e['hitPoints']-e.get('amount',0))/e['maxHitPoints']<.5))
    for e in r.events('Casts','Friendlies',check=False):
        if e.get('sourceID')==hp and e.get('resourceActor')==1 and e.get('spellPower'): sps.append(e['spellPower']); mx=e['maxHitPoints']
    print(i,'spell power med',S.median(sps) if sps else None,'max hp',mx, 'combat', {k:v for k,v in d['pl'][hp].items() if k in('stats','talents','gear') and k=='stats'}); rep('log',E)
for db in('oq',):
    d=sqlite3.connect(f'file:../{db}.sqlite?mode=ro',uri=True); un=dict(d.execute('select id,name from unit'))
    for K in pickle.load(open(db+'.pkl','rb')):
        if K['inst'] not in(2,): continue
        pass
    E=C.defaultdict(list); K=pickle.load(open(db+'.pkl','rb'))
    for k in K:
        by={v[1]:g for g,v in k['M'].items()}; A=C.defaultdict(list)
        for t,g,sp,w in d.execute('select t,guid,spell,what from member_aura where instance_id=? and run_id=(select max(run_id) from keystone_run) and spell in(31884,53563,156910,1244893) order by t,id',(k['inst'],)): A[g,sp].append((t,w))
        def h(g,s,t):
            v=False
            for x,w in A.get((g,s),()):
                if x>t: break
                v=w!=2
            return v
        for t,sp,ta,am,ef,fl,hp_,mh in d.execute('select t,spell,target,amount,effective,flags,target_hp,target_max_hp from heal_done where guid=? and run_id=(select max(run_id) from keystone_run) and t>?',(k['h'],k['st'])):
            if sp in SP: E[k['route']].append((SP[sp],am,bool((fl or 0)&2) if False else fl,h(k['h'],31884,t),any(h(by.get(un.get(ta)),b,t) for b in(53563,156910,1244893)),mh and (hp_-ef)/mh<.5))
    for ro,e in E.items(): print(ro,'flags',C.Counter(x[2] for x in e)); rep('ours',e)
