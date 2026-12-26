#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8", "numpy>=2,<3"]
# ///
"""The logged players whose stat sheet no set of buffs meets: the rating the sheet holds over the gear, its nearest set of buffs, and the auras at the pull."""
import sys, importlib.machinery, importlib.util
def load(n,p):
    L=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,L)); sys.modules[n]=m; L.exec_module(m); return m
m=load('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); s=load('stlib','/home/accoleon/wowmidnight/tools/stage-library/stage-library')
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
CLS=dict(Warrior=1,Paladin=2,Hunter=3,Rogue=4,Priest=5,DeathKnight=6,Shaman=7,Mage=8,Warlock=9,Monk=10,Druid=11,DemonHunter=12,Evoker=13)
G=s.GearStats() if hasattr(s,'GearStats') else None
for ref in sys.argv[1:]:
    r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    seen=set()
    for e in r.events('CombatantInfo','Friendlies',extra_ok=True,check=False):
        a=e.get('sourceID')
        if a not in P or a in seen: continue
        seen.add(a); f=G.converted_pairs(e,CLS[P[a]['cls']])
        sheet=s.event_sheet(e)
        print(ref,P[a]['cls'],P[a]['spec'],'error',f['error'],'buffs',f['buffs'],'left',f['left'],'over the budget',f['over'],'sheet',sheet)
        if f['error'] is None:
            print('    auras',[(x['ability'],ab.get(x['ability'],x.get('name')),x.get('stacks')) for x in e.get('auras') or []])
            near=sorted(((abs(f['over']-sum(v.values())),n,v) for n,v in G.buff_sets([dict(g,slot=i) for i,g in enumerate(e['gear'])],None,None)),key=lambda x:x[0])[:4]
            print('    nearest sets of buffs',near)
