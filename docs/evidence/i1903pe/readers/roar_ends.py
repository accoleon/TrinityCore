#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Every Frigid Roar 1309919 on a player in the stored logs that fell before its 15 s, with the casts by or on that player from 0.5 s before to its end."""
import sys, importlib.machinery, importlib.util, re, glob, os
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs'); S=1309919
for ref in sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json')):
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException: continue
    ev=lambda d: r.events(d,'Friendlies',extra_ok=True,check=False)
    db=[e for e in ev('Debuffs') if e.get('targetID') in P and e.get('abilityGameID')==S]
    if not db: continue
    cs=ev('Casts'); bf=ev('Buffs'); dead=[(e['timestamp'],e.get('targetID')) for e in ev('Deaths')]
    up={}
    for e in db:
        k=(e['targetID'],e.get('sourceInstance'))
        if e['type']=='applydebuff': up[k]=e['timestamp']
        elif e['type']=='removedebuff' and k in up:
            a=up.pop(k); b=e['timestamp']; who=k[0]; d=(b-a)/1000
            c=[(e2['timestamp']-b,ab.get(e2['abilityGameID']),e2['abilityGameID'],'' if e2['sourceID']==who else 'by '+P.get(e2['sourceID'],{}).get('spec','?')) for e2 in cs if e2['type']=='cast' and b-500<=e2['timestamp']<=b+50 and (e2.get('sourceID')==who or e2.get('targetID')==who)]
            u=[(e2['timestamp']-b,ab.get(e2['abilityGameID']),e2['abilityGameID']) for e2 in bf if e2['type']=='applybuff' and b-100<=e2['timestamp']<=b+50 and e2.get('targetID')==who]
            x=any(abs(t-b)<300 and w==who for t,w in dead)
            print(ref,P[who]['spec'],round(r.fs(a),1),f'stood {d:.1f}','DIED' if x else '',('casts '+str(c)+' auras '+str(u)) if d<14.5 else 'full')
