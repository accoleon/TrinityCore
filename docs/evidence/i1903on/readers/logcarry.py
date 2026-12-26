#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The +20 logs: creatures alive in the fight as the Sentinel of Winter is pulled and until when each is hit. logcarry.py"""
import sys, importlib.machinery, importlib.util
from collections import defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); own=r.owner()
    seen=defaultdict(list)
    for e in r.events('DamageDone'):
        if own.get(e.get('sourceID'),e.get('sourceID')) in P and e.get('targetID') not in P: seen[(act.get(e['targetID'],{}).get('name'),e.get('targetInstance',1))].append(r.fs(e['timestamp']))
    b=[t for (n,_),ts in seen.items() if n=='Sentinel of Winter' for t in ts]
    if not b: continue
    a,z=min(b),max(b)
    print(ref,f'Sentinel {a:.0f}-{z:.0f}',[(n,round(ts[0]),round(ts[-1])) for (n,i),ts in ((k,sorted(v)) for k,v in seen.items()) if ts[0]<a-1 and ts[-1]>a+2 and n!='Sentinel of Winter'],'added',[(n,round(ts[0]),round(ts[-1])) for (n,i),ts in ((k,sorted(v)) for k,v in seen.items()) if a<=ts[0]<z and n not in('Sentinel of Winter','Fractured Shivercore')][:8])
