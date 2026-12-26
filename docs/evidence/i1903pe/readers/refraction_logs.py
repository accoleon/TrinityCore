#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Refraction 1309786 in the stored logs: its buff and tick events on the mage, and what share of a hit goes into it with and without Mirror Image."""
import sys, importlib.machinery, importlib.util, collections, re, glob, os, statistics as st
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: continue
    for a in [a for a,p in P.items() if p['cls']=='Mage']:
        ev=lambda d,h='Friendlies': r.events(d,h,extra_ok=True,check=False)
        cs=ev('Casts'); dt=ev('DamageTaken'); bf=ev('Buffs'); db=ev('Debuffs')
        press=[r.fs(e['timestamp']) for e in cs if e.get('abilityGameID')==55342 and e.get('sourceID')==a and e['type']=='cast']
        X=collections.Counter((e['abilityGameID'],ab.get(e['abilityGameID']),e['type'],d) for d,L_ in (('buff',bf),('debuff',db)) for e in L_ if e.get('targetID')==a and e.get('abilityGameID') in (1309786,1309787,1309793))
        tk=[e for e in dt if e.get('targetID')==a and e.get('abilityGameID')==1309786]
        al=[e for e in dt if e.get('targetID')==a and e.get('abilityGameID')!=1309786]
        tot=lambda L_:sum(e['amount']+e.get('absorbed',0) for e in L_)
        ci=[e for e in ev('CombatantInfo') if e.get('sourceID')==a] if True else []
        print(ref,P[a]['spec'],'presses',len(press),'auras',dict(X),'ticks',len(tk),'refracted',tot(tk),'other taken',tot(al),'share',round(tot(tk)/max(1,tot(tk)+tot(al)),3))
        if tk:
            inside=lambda t:any(x<=t<=x+15 for x in press); q={True:[],False:[]}
            for e in al:
                if e.get('unmitigatedAmount'): q[inside(r.fs(e['timestamp']))].append(((e['amount']+e.get('absorbed',0)+e.get('overkill',0))/e['unmitigatedAmount'],e['abilityGameID']))
            by=collections.defaultdict(lambda:{True:[],False:[]})
            for k in q:
                for v,s in q[k]: by[s][k].append(round(v,3))
            for s,v in by.items():
                if v[True]: print('    ',s,ab.get(s),'with',collections.Counter(v[True]).most_common(4),'without',collections.Counter(v[False]).most_common(5))
            print('     first ticks',[(round(r.fs(e['timestamp']),1),e['amount'],e.get('absorbed',0),e.get('unmitigatedAmount'),e.get('hitType')) for e in tk[:14]])
            t0=r.fs(tk[0]['timestamp']); print('     hits before',[(round(r.fs(e['timestamp']),1),e['abilityGameID'],e['amount'],e.get('absorbed',0),e.get('unmitigatedAmount')) for e in al if t0-9<r.fs(e['timestamp'])<t0+10][:12])
