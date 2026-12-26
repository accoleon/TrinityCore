#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The logs at The Hoardmonger: members' places at each bellow (yards from the boss, map coordinates), how far each is thrown, and every other creature hit in the fight. loghoard.py"""
import sys, importlib.machinery, importlib.util, math
from collections import defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); pos=r.positions()
    nm=lambda i:(act.get(i) or {}).get('name','?') if isinstance(act.get(i),dict) else str(act.get(i))
    def at(i,t):
        s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,3) if s else None; return x and (x[1],x[2])
    dd=[(r.fs(e['timestamp']),nm(e.get('targetID')),e.get('targetInstance',0),e.get('sourceID')) for e in r.events('DamageDone','Friendlies')]
    H=[t for t,n,i,s in dd if n=='The Hoardmonger']
    if not H: print(ref,'no boss',list(act.items())[:2]); continue
    a,b=min(H),max(H); print('==',ref,f'boss {a:.0f}-{b:.0f} s')
    C=defaultdict(list)
    for t,n,i,s in dd:
        if a-3<=t<=b and n!='The Hoardmonger': C[(n,i)].append(t)
    print('  others hit:',[(n,i,round(min(v)-a),round(max(v)-a),len(v)) for (n,i),v in sorted(C.items(),key=lambda q:min(q[1]))])
    dt=[(r.fs(e['timestamp']),e.get('abilityGameID'),e.get('targetID')) for e in r.events('DamageTaken','Friendlies')]
    B=[]
    for t,s,g in dt:
        if s in (1235125,1235129,1235072) or 'Bellow' in str(ab.get(s)):
            if a<=t<=b+1 and (not B or t-B[-1]>4): B.append(t)
    for t in B:
        o=[]
        for i,p in P.items():
            x=at(i,t-0.3); y=at(i,t+1.8)
            o.append(f"{p['spec'].split('-')[1][:6]}{'*' if p['role']=='tank' else ''} {tuple(round(v) for v in x) if x else None}->{tuple(round(v) for v in y) if y else None}")
        print(f'  bellow {t-a:.0f}:',' '.join(o))
