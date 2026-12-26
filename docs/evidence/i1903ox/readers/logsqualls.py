#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The logs at the Sentinel: per Raging Squall cast 1235623, yards each member walks in the 1.5 s after it began to act, and every touch 1235641. logsqualls.py"""
import sys, importlib.machinery, importlib.util, math, statistics as st
from collections import defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
walk=defaultdict(list); tot=[0,0]
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950','26968381','26976463','27177711','27217303','27263458'):
    try: r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); pos=r.positions()
    except Exception as x: print(ref,x); continue
    def at(i,t):
        s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,1) if s else None; return x and (x[1],x[2])
    C=[r.fs(e['timestamp']) for e in r.events('Casts','Enemies') if e.get('abilityGameID')==1235623 and e['type']=='cast']
    H=[(r.fs(e['timestamp']),e['targetID'],e.get('amount',0)) for e in r.events('DamageTaken','Friendlies') if e.get('abilityGameID')==1235641 and e.get('targetID') in P and e.get('amount',0)+e.get('absorbed',0)>0]
    tot[0]+=len(C); tot[1]+=len(H)
    for t in C:
        for g in P:
            a,b=at(g,t),at(g,t+1.5)
            if a and b: walk[P[g]['role']].append(math.dist(a,b))
    print('==',ref,'casts',[round(t) for t in C],'touches',[(round(t),P[g]['spec'],n,min((round(t-q,1) for q in C if q<=t),default=None)) for t,g,n in H])
print('casts',tot[0],'touches',tot[1])
for k,v in walk.items(): v.sort(); print(k,'walks in 1.5 s after the cast: n',len(v),'median',round(st.median(v),1),'p90',round(v[int(len(v)*.9)],1),'still (under 1 yd)',round(sum(x<1 for x in v)/len(v),2))
