#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The logs at Loa Speaker Nanea: per Earthquake hit 1247366, who is hit (the carriers), yards between the two carriers and to the nearest other member, and yards each walked in the 3 s before. lognanea.py"""
import sys, importlib.machinery, importlib.util, math
from collections import defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); pos=r.positions()
    def at(i,t):
        s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,3) if s else None; return x and (x[1],x[2])
    H=defaultdict(list)
    for e in r.events('DamageTaken','Friendlies'):
        if e.get('abilityGameID')==1247366 and e.get('targetID') in P:
            t=r.fs(e['timestamp']); k=next((q for q in H if abs(q-t)<1.5),t); H[k].append((e['targetID'],e.get('amount',0),e.get('absorbed',0)))
    print('==',ref)
    for t,v in sorted(H.items()):
        ids=sorted({g for g,_,_ in v}); hits={g:sum(1 for a in v if a[0]==g) for g in ids}
        d=[math.dist(at(a,t),at(b,t)) for a in ids for b in ids if a<b and at(a,t) and at(b,t)]
        o=[]
        for g in ids:
            y=[math.dist(at(g,t),at(q,t)) for q in P if q not in ids and at(g,t) and at(q,t)]; w=math.dist(at(g,t-4),at(g,t)) if at(g,t-4) and at(g,t) else -1
            o.append(f"{P[g]['spec'].split('-')[1][:7]} x{hits[g]} {round(sum(a+b for q,a,b in v if q==g)/1e3)}k near {min(y):.0f} walked {w:.0f} at {tuple(round(q) for q in at(g,t))}" if y else P[g]['spec'])
        print(f"  {t:.0f} apart {[round(x) for x in d]} | "+' | '.join(o))
