#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
import sys, importlib.machinery, importlib.util, math, collections,re
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
S=1309919
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
for ref in sys.argv[1:]:
    r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master(); pos=r.positions()
    keys=lambda i:[k for k in pos if k.split('.')[0]==str(i)]
    def samp(i,a,b): return sorted(s[:3] for k in keys(i) for s in pos[k] if a<=s[0]<=b)
    ev=r.events('Casts','Enemies',extra_ok=True,check=False)
    L_=[(r.fs(e['timestamp']),e.get('sourceID'),e.get('sourceInstance',1),e.get('x'),e.get('y')) for e in ev if e.get('abilityGameID')==S and e['type']=='cast']
    try: db=[(r.fs(e['timestamp']),e['type'],e.get('targetID'),e.get('stack')) for e in r.events('Debuffs','Friendlies',extra_ok=True,check=False) if e.get('abilityGameID')==S]
    except BaseException: db=[]
    seen=0
    for t,s,n,x,y in L_:
        if t-seen<4: continue
        seen=t
        near=[q for q in L_ if t<=q[0]<t+15]
        print('==',ref,f'land {t:.1f}',[(round(q[0]-t,1),q[2]) for q in near],'mauler',(x or 0)/100,(y or 0)/100, 'debuffs',[(round(a-t,1),b,P.get(c,{}).get('spec'),d) for a,b,c,d in db if t-1<a<t+17])
        for i,p in P.items():
            q=samp(i,t-2,t+17)
            sp=[]
            for a,b in zip(q,q[1:]):
                if b[0]-a[0]>0.25: sp.append((round(a[0]-t,1),round(math.dist(a[1:],b[1:])/(b[0]-a[0]),1)))
            z=m.mpc.near_sample(q,t,3) if q else None
            cs=[(round(r.fs(e['timestamp'])-t,1),ab.get(e['abilityGameID'])) for e in r.events('Casts','Friendlies',t-1,t+15,extra_ok=True,check=False) if e.get('sourceID')==i and e['type']=='cast']
            cs=[(a,b if isinstance(b,str) else (b or {}).get('name')) for a,b in cs]
            print('  ',p['spec'],p['role'],'at',z and tuple(round(v) for v in z[1:3]),'speeds',sp[:22]); print('       casts',[f'{a} {b}' for a,b in cs][:26])
