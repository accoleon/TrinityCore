#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The +20 logs at the Sentinel of Winter: who takes each Rimeshatter hit 1263590 or Rime Detonation 1263597, seconds since the storm's cast 1235656, yards from the boss and the tank, health, own casts in the 6 s before. logsoak.py"""
import sys, importlib.machinery, importlib.util, math
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); pos=r.positions()
    def at(i,t):
        s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,3) if s else None; return x and (x[1],x[2])
    storms=[]
    for k in ('Enemies','Hostile'):
        try:
            for e in r.events('Casts',k):
                if e.get('abilityGameID')==1235656: storms.append((r.fs(e['timestamp']),e['type']))
            break
        except Exception as x: print(k,x)
    print('==',ref,'storms',[(round(a,1),b) for a,b in storms])
    casts=[(r.fs(e['timestamp']),e['sourceID'],e.get('abilityGameID')) for e in r.events('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in P]
    T=next(i for i,p in P.items() if p['role']=='tank')
    dt=[e for e in r.events('DamageTaken') if e['type']=='damage']
    ft=[(r.fs(e['timestamp']),e['targetID']) for e in dt if e.get('abilityGameID')==1235658]
    for e in dt:
        if e.get('abilityGameID') in (1263590,1263597):
            t=r.fs(e['timestamp']); g=e['targetID']; u=[a for a,_ in storms if a<=t]; p,q=at(g,t),at(T,t)
            tick=sorted({round(a,1) for a,_ in ft if abs(a-t)<6})
            print(f"{t:7.1f} {'SOAK' if e['abilityGameID']==1263590 else 'DETO'} {P.get(g,{}).get('spec')} {e.get('amount',0)/1e3:.0f}k abs {e.get('absorbed',0)/1e3:.0f}k; storm cast {t-u[-1]:.1f} s ago" if u else f"{t:7.1f} {e['abilityGameID']} {P.get(g,{}).get('spec')} no storm yet", f"tank {math.dist(p,q):.0f} yd" if p and q else '', p and [round(v) for v in p], q and [round(v) for v in q],'storm ticks near',len(tick),'casts',[f"{ab.get(s,'?')}" for a,h,s in casts if h==g and t-7<=a<=t+1][:9] if e['abilityGameID']==1263590 else '')
