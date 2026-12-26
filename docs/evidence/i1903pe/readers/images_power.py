#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The images' Frostbolt 59638 in the logs against the mage's intellect: the plain hit over intellect x the client's coefficient x (1 + Versatility)."""
import sys, importlib.machinery, importlib.util, os, glob, statistics as st
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs'); COEF=0.0315
for ref in sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json')):
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException: continue
    for a in [a for a,p in P.items() if p['cls']=='Mage']:
        pets={i for i,x in act.items() if x.get('petOwner')==a and 'Mirror' in (x.get('name') or '')}
        h=[e for e in r.events('DamageDone','Friendlies',extra_ok=True,check=False) if e.get('sourceID') in pets and e.get('hitType')==1]
        if not h: continue
        try: ci=next((e for e in r.events('CombatantInfo','Friendlies',extra_ok=True,check=False) if e.get('sourceID')==a),{})
        except KeyError: ci={}
        sp=[e['spellPower'] for d in ('Casts','DamageDone') for e in r.events(d,'Friendlies',extra_ok=True,check=False) if e.get('sourceID')==a and e.get('spellPower')]
        petsp=[e['spellPower'] for e in h if e.get('spellPower')]
        v=(ci.get('versatilityDamageDone') or 0)/54/100
        hit=st.median(e['amount']+e.get('absorbed',0) for e in h); un=[e['unmitigatedAmount'] for e in h if e.get('unmitigatedAmount')]
        i=ci.get('intellect') or 0; s=st.median(sp) if sp else 0
        print(ref,P[a]['spec'],'hit',hit,'unmitigated',st.median(un) if un else None,'intellect at the pull',i,'spell power in the events',s,'images',st.median(petsp) if petsp else None,'versatility',round(v,3),'share by intellect',round(hit/(i*COEF*(1+v)),3) if i else None,'by spell power',round(hit/(s*COEF*(1+v)),3) if s else None)
