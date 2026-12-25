#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""One logged player's stretch: hits, heals, its casts and the healer's, yards to the tank and the healer. loglife.py RUN SPEC FROM TO"""
import sys, importlib.machinery, importlib.util, math
from collections import Counter, defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
r=m.mpc.resolve_ref(sys.argv[1],m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); own=r.owner(); act,ab=r.master(); a,b=float(sys.argv[3]),float(sys.argv[4])
g=next(i for i,p in P.items() if p['spec']==sys.argv[2]); T=next(i for i,p in P.items() if p['role']=='tank'); H=next(i for i,p in P.items() if p['role']=='healer'); out=[]
n=lambda i:f"{ab.get(i,'?')} {i}"
for e in r.events('DamageTaken'):
    t=r.fs(e['timestamp'])
    if e.get('targetID')==g and a<=t<=b and e['type']=='damage': out.append((t,f"  HIT {act.get(e.get('sourceID'),{}).get('name')} {n(e.get('abilityGameID'))} {(e.get('amount',0)+e.get('absorbed',0))/1e3:.0f}k, health -{e.get('amount',0)/1e3:.0f}k, absorbed {e.get('absorbed',0)/1e3:.0f}k"+(f", health {e['hitPoints']}/{e.get('maxHitPoints')}" if 'hitPoints' in e else '')))
for e in r.events('Healing'):
    t=r.fs(e['timestamp'])
    if e.get('targetID')==g and a<=t<=b and e['type']=='heal' and e.get('amount',0)>5000: out.append((t,f"  heal by {P.get(own.get(e.get('sourceID'),e.get('sourceID')),{}).get('spec')} {n(e.get('abilityGameID'))} {e['amount']/1e3:.0f}k"))
for e in r.events('Casts','Friendlies'):
    t=r.fs(e['timestamp'])
    if a<=t<=b and e.get('sourceID') in (g,H) and e['type'] in('cast','begincast') and not e.get('fake'): out.append((t,f"{'' if e['sourceID']==g else 'HEALER '}{e['type']} {n(e.get('abilityGameID'))} at {P.get(e.get('targetID'),{}).get('spec',act.get(e.get('targetID'),{}).get('name'))}"))
pos=r.positions()
def at(i,t):
    s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,5) if s else None; return x and (x[1],x[2])
for t in range(int(a),int(b)+1):
    p,q,h=at(g,t),at(T,t),at(H,t)
    if p and q and h: out.append((t,f"== tank {math.dist(p,q):.0f} yd, healer {math.dist(p,h):.0f} yd"))
for t,x in sorted(out): print(f'{t:7.1f} {x}')
