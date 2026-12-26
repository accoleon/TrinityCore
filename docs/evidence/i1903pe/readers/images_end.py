#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""What makes an image of Mirror Image go early: the hits on the mage while three images stand, by spell, tick flag and whether an image falls silent after them."""
import sys, importlib.machinery, importlib.util, collections, re, glob, os
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: continue
    for a in [a for a,p in P.items() if p['cls']=='Mage']:
        ev=lambda d,h='Friendlies': r.events(d,h,extra_ok=True,check=False)
        cs=ev('Casts'); dd=ev('DamageDone'); dt=ev('DamageTaken'); hl=ev('Healing')
        press=[r.fs(e['timestamp']) for e in cs if e.get('abilityGameID')==55342 and e.get('sourceID')==a and e['type']=='cast']
        pets={i for i,x in act.items() if x.get('petOwner')==a and x.get('gameID')==31216}
        for t in press:
            I=collections.defaultdict(list)
            for e in dd:
                x=r.fs(e['timestamp'])-t
                if e.get('sourceID') in pets and 0<=x<=20: I[e.get('sourceInstance',1)].append(round(x,1))
            if len(I)<2: continue
            top=max(v[-1] for v in I.values()); gone={k:v[-1] for k,v in I.items() if v[-1]<top-2.2}
            H=[(round(r.fs(e['timestamp'])-t,1),ab.get(e['abilityGameID']),e['abilityGameID'],'tick' if e.get('tick') else '',e['amount'],e.get('absorbed',0),e.get('hitType')) for e in dt if e.get('targetID')==a and 0<=r.fs(e['timestamp'])-t<=15]
            nt=[h for h in H if not h[3]]
            R=[round(r.fs(e['timestamp'])-t,1) for e in hl if e.get('abilityGameID')==382998 and e.get('targetID')==a and 0<=r.fs(e['timestamp'])-t<=16]
            print(ref,round(t),'images',len(I),'gone early',gone,'Reabsorption',R); 
            for h in nt: print('      ',h)
