"""refwind.py - the reference's Harsh Winds (1252825) rows and Sheltered (1233904) aura changes per player -> refwind.json"""
import json; import sys; sys.path.insert(0,'.'); from lib import W
import importlib.util,importlib.machinery
l=importlib.machinery.SourceFileLoader('mpc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mpc',l)); sys.modules['mpc']=m; l.exec_module(m)
r=m.resolve_ref('26582959',m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')); pl=r.players(); O=[]
for dt in('DamageTaken','Buffs'):
    for h in('Friendlies','Enemies'):
        for e in r.events(dt,h,check=False,extra_ok=True):
            if e.get('abilityGameID') in(1252825,1233904) and e.get('targetID') in pl: O.append((round(r.fs(e['timestamp']),2),pl[e['targetID']]['spec'].split('-')[1],e['abilityGameID'],e['type'],e.get('amount')))
json.dump(sorted(O,key=lambda x:x[0]),open(W+'refwind.json','w'))
import collections; print(collections.Counter((x[2],x[3]) for x in O))
c=[]
for x in sorted(O):
    if x[2]==1252825 and x[3]=='damage' and (not c or x[0]-c[-1][1]>20): c.append([x[0],x[0],set()])
    if x[2]==1252825 and x[3]=='damage': c[-1][1]=x[0]; c[-1][2].add(x[1][:4])
print([(a,b,sorted(s)) for a,b,s in c])
