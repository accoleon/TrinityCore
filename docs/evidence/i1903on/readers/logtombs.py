#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The +20 logs: each wave of Glacial Tomb 1241464 with the seconds from a member's first tick to its last (one every 2 s), the tank's place in the order of freeing, and the Pulverize 1240280 hits in the 12 s after. logtombs.py"""
import sys, importlib.machinery, importlib.util
from collections import defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
first=last=n=0; tk=[]; ot=[]
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players()
    tick=defaultdict(list)
    for e in r.events('DamageTaken'):
        if e.get('abilityGameID')==1241464 and e.get('targetID') in P and e['type']=='damage': tick[e['targetID']].append(r.fs(e['timestamp']))
    held=[]
    for g,ts in tick.items():
        a=p=None
        for t in sorted(ts):
            if p is None or t-p>3.5:
                if a is not None: held.append((a,p,g))
                a=t
            p=t
        if a is not None: held.append((a,p,g))
    pul=[(r.fs(e['timestamp']),e['targetID'],e.get('amount',0),e.get('absorbed',0)) for e in r.events('DamageTaken') if e.get('abilityGameID')==1240280 and e['type']=='damage']
    waves=defaultdict(list)
    for a,b,g in sorted(held):
        w=next((x for x in waves if abs(x-a)<1.5),a); waves[w].append((b-a,P[g]['spec'],P[g]['role']))
    print('==',ref)
    for w,v in waves.items():
        v.sort(); tank=[i for i,x in enumerate(v) if x[2]=='tank']
        if tank and len(v)>1: n+=1; first+=tank[0]==0; last+=tank[0]==len(v)-1
        tk+=[x[0] for x in v if x[2]=='tank']; ot+=[x[0] for x in v if x[2]!='tank']
        print(f"  {w:7.1f}",', '.join(f"{s} {d:.1f}{' TANK' if ro=='tank' else ''}" for d,s,ro in v),'| Pulverize',[(round(t-w,1),P[g]['spec'],f'{(x+y)//1000}k') for t,g,x,y in pul if 0<t-w<12])
print('waves with the tank and others held',n,'tank freed first',first,'last',last); tk.sort(); ot.sort(); print('held s median tank',tk[len(tk)//2:][:1],'others',ot[len(ot)//2:][:1],'max tank',tk[-3:],'others',ot[-3:])
