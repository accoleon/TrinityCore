#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""When the logged mages press Mirror Image 55342: health, seconds in the fight at hand, the wait since it was ready, enemies struck in the last 5 s,
the damage taken in the 5 s before and the 15 s after, and the auras gained within 3 s of it; beside it the same of a moment every 5 s of combat."""
import sys, importlib.machinery, importlib.util, collections, os, glob, statistics as st
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
A=[];B=[]
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException: continue
    for a,p in P.items():
        if p['cls']!='Mage': continue
        ev=lambda d: r.events(d,'Friendlies',extra_ok=True,check=False)
        F=r.fs
        press=[F(e['timestamp']) for e in ev('Casts') if e.get('abilityGameID')==55342 and e.get('sourceID')==a and e['type']=='cast']
        if not press: continue
        dt=[e for e in ev('DamageTaken') if e.get('targetID')==a]
        dd=[(F(e['timestamp']),(e.get('targetID'),e.get('targetInstance'))) for e in ev('DamageDone') if e.get('sourceID')==a]
        cs=[(F(e['timestamp']),e['abilityGameID']) for e in ev('Casts') if e.get('sourceID')==a and e['type']=='cast']
        hp=sorted((F(e['timestamp']),100*e['hitPoints']/e['maxHitPoints'],e['maxHitPoints']) for d in ('DamageTaken','Healing','Casts') for e in ev(d) if e.get('maxHitPoints') and ((d=='Casts' and e.get('sourceID')==a) or (d!='Casts' and e.get('targetID')==a)))
        maxhp=st.median(x[2] for x in hp) if hp else 1
        D=[(F(e['timestamp']),e['amount']+e.get('absorbed',0)) for e in dt]
        tt=sorted(t for t,_ in dd)
        starts=[t for i,t in enumerate(tt) if i==0 or t-tt[i-1]>6]
        def at(t):
            h=[x for x in hp if x[0]<=t]
            s=[x for x in starts if x<=t+1]
            return dict(hp=h[-1][1] if h else 100,into=t-s[-1] if s else -1,n=len({k for x,k in dd if t-5<=x<=t}),before=100*sum(v for x,v in D if t-5<=x<t)/maxhp,after=100*sum(v for x,v in D if t<=x<t+15)/maxhp)
        for i,t in enumerate(press):
            q=at(t); A.append(q); near=[ab.get(s,s) for x,s in cs if t-3<=x<=t+3 and s!=55342]
            print(ref,p['spec'],f"{t:7.1f} hp {q['hp']:.0f} into {q['into']:.0f} s enemies {q['n']} before {q['before']:.0f}% after {q['after']:.0f}% wait {t-press[i-1]-120 if i else 0:.0f}",near)
        for t in range(10,int(max(tt)),5):
            if any(abs(t-x)<3 for x in tt): B.append(at(t))
for k in ('hp','into','n','before','after'):
    q=lambda X:[round(v) for v in st.quantiles([x[k] for x in X],n=4)]
    print(k,'at a press',q(A),'at any fighting moment',q(B))
