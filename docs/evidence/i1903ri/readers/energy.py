"""energy.py: energy between two casts of a logged Subtlety rogue against the time, the stored points gained and a take of stored points (least squares per log)"""
import bisect
exec(open('rog6.py').read().split("def run(")[0])
import numpy as np
for rid in ('26968381','26976463','27177711','27217303','27263458'):
    r=m.resolve_ref(rid,c); pl=r.players(); p=next(i for i,q in pl.items() if 'Subtlety' in q['spec'])
    ev=sorted((e for e in r.events('Buffs') if e.get('targetID')==p),key=lambda e:e['timestamp'])
    G=[];D=[];cur=0;sd=[];a=None
    for e in ev:
        if e['abilityGameID']==185422:
            if e['type']=='applybuff': a=e['timestamp']
            elif e['type']=='removebuff' and a: sd.append((a,e['timestamp']+0)); a=None
        if e['abilityGameID']!=196911: continue
        new={'applybuff':1,'removebuff':0}.get(e['type'],e.get('stack',cur))
        (G if new>cur else D).append(e['timestamp']) if new!=cur else None
        cur=new
    ms=[e['timestamp'] for e in ev if e['abilityGameID']==196980 and e['type']=='applybuff']
    cs=[]
    for e in r.events('Casts'):
        if e.get('sourceID')==p and e['type']=='cast':
            q=[x for x in e.get('classResources') or [] if x.get('type')==3]
            if q: cs.append((e['timestamp'],e['abilityGameID'],q[0]['amount'],q[0]['max'],q[0].get('cost') or 0))
    X=[];Y=[]
    # stored combo points: the grant 60-160 ms after a take is the take's own
    own=set()
    for d in D:
        for i in range(bisect.bisect_left(G,d+60),bisect.bisect_right(G,d+160)):
            if i not in own: own.add(i); break
    G2=[g for i,g in enumerate(G) if i not in own]
    n=lambda L,x,y: bisect.bisect_left(L,y)-bisect.bisect_left(L,x)
    FIN=(196819,319175,280719,441776)
    for (t0,a0,e0,m0,c0),(t1,a1,e1,m1,c1) in zip(cs,cs[1:]):
        dt=(t1-t0)/1e3
        if not .3<dt<2.5 or e1>=m1-12 or c0<=0: continue
        if any(t0-3500<x<t1 for x in ms): continue
        X.append([dt,n(G2,t0,t1),n(D,t0+0,t1-110),float(a0 in FIN),1]); Y.append(e1-(e0-c0))
    X=np.array(X);Y=np.array(Y,float); b,res,_,_=np.linalg.lstsq(X,Y,rcond=None); err=np.sqrt(np.diag(np.linalg.inv(X.T@X))*((Y-X@b)**2).sum()/(len(Y)-5))
    print(rid,len(Y),' '.join(f"{nm} {v:.1f}+-{s:.1f}" for nm,v,s in zip(('per s','per stored gain','per take','finisher','const'),b,err)))
