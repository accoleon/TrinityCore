#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Nature's Swiftness 378081 of the logged Restoration Shamans: second, who the next heal within 2 s hits and that one's health before. nslog.py"""
import sys, importlib.machinery, importlib.util
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
for ref in ('23351536','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master()
    casts=[e for e in r.events('Casts','Friendlies') if e['type']=='cast' and P.get(e.get('sourceID'),{}).get('spec')=='Shaman-Restoration']
    ns=[r.fs(e['timestamp']) for e in casts if e.get('abilityGameID')==378081]
    dmg=[(r.fs(e['timestamp']),e['targetID'],e.get('hitPoints'),e.get('maxHitPoints')) for e in r.events('DamageTaken') if e.get('targetID') in P and e.get('maxHitPoints')]
    print(ref,len(ns))
    for t in ns:
        nxt=next((e for e in casts if 0<=r.fs(e['timestamp'])-t<3 and e.get('abilityGameID') in (8004,77472,1064)),None)
        g=nxt and nxt.get('targetID'); hp=[100*h//mx for a,b,h,mx in dmg if b==g and t-2<a<=t+0.3]
        low=min(((100*h//mx,P[b]['spec']) for a,b,h,mx in dmg if t-2<a<=t+0.3),default=None)
        print(f"  {t:7.1f} next {ab.get(nxt['abilityGameID']) if nxt else None} on {P[g]['spec'] if g in P else g}, its lowest % in the 2 s before {min(hp,default=None)}; lowest of the party {low}")
