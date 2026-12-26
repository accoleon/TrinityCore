#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8", "numpy>=2,<3"]
# ///
"""Every logged player of the stored Den of Nalorakk runs: whether a set of buffs meets the stat sheet, by food, flask and the use of each item bonus."""
import sys, importlib.machinery, importlib.util, glob, os, collections
def load(n,p):
    L=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,L)); sys.modules[n]=m; L.exec_module(m); return m
m=load('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); s=load('stlib','/home/accoleon/wowmidnight/tools/stage-library/stage-library')
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
CLS=dict(Warrior=1,Paladin=2,Hunter=3,Rogue=4,Priest=5,DeathKnight=6,Shaman=7,Mage=8,Warlock=9,Monk=10,Druid=11,DemonHunter=12,Evoker=13)
G=s.GearStats(); food=collections.defaultdict(collections.Counter); flask=collections.defaultdict(collections.Counter); overs=collections.defaultdict(list); item=collections.defaultdict(collections.Counter); n=collections.Counter()
for ref in sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json')):
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException: continue
    seen=set()
    try: E=r.events('CombatantInfo','Friendlies',extra_ok=True,check=False)
    except KeyError: print(ref,'no CombatantInfo stored'); continue
    for e in E:
        a=e.get('sourceID')
        if a not in P or a in seen: continue
        seen.add(a); f=G.converted_pairs(e,CLS[P[a]['cls']])
        if not f: continue
        ok='met' if f['error'] is not None else 'not met'; n[ok]+=1
        F=[(x['ability'],ab.get(x['ability'])) for x in e.get('auras') or []]
        fd=tuple(x for x in F if 'Fed' in str(x[1])); fl=tuple(x for x in F if 'Flask' in str(x[1]))
        food[fd][ok]+=1; flask[fl][ok]+=1
        for g in e['gear']:
            for b in g.get('bonusIDs') or []: item['bonus',b][ok]+=1
            item['item',g.get('id')][ok]+=1
        for x in F: item['aura',x[0],x[1]][ok]+=1
        if ok=='not met': print(ref,P[a]['cls'],P[a]['spec'],'over the budget',f['over'],'left',f['left'],'food',fd,'flask',fl,'converted off',[g.get('id') for g in e['gear'] if not g.get('id')])
print(n); print('food'); [print('  ',k,dict(v)) for k,v in food.items()]; print('flask'); [print('  ',k,dict(v)) for k,v in flask.items()]
base=n['not met']/sum(n.values())
print('items, bonuses and auras most often on an unmet sheet'); [print('  ',k,dict(v)) for k,v in sorted(item.items(),key=lambda kv:-(kv[1]['not met']-base*sum(kv[1].values()))/ (sum(kv[1].values())**.5))[:14]]
