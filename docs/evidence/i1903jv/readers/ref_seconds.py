"""ref_seconds.py: the reference's pull at 84-96 s and 194-218 s (bellows 3 and 6, volley 5): the healer's casts and mana, everyone's defensives, the lowest health of each second"""
from ref import *
for lo,hi in((84,97),(194,220)):
    print(f'-- {lo}-{hi} s'); H=collections.defaultdict(lambda:101.)
    for k in('DamageTaken','Healing'):
        for e in ev(k,a=270+lo-1,b=270+hi+1):
            if e.get('hitPoints') is not None and e.get('maxHitPoints') and e.get('targetID') in pl and e.get('resourceActor')==2:
                s=int(e['s']); p=100*e['hitPoints']/e['maxHitPoints']; n=pl[e['targetID']]['spec'][:6]; H[s,n]=min(H[s,n],p)
    C=collections.defaultdict(list); M={}
    for e in ev('Casts',a=270+lo-1,b=270+hi+1):
        if e['type']!='cast' or e['sourceID'] not in pl: continue
        n=pl[e['sourceID']]['spec'][:6]; w=ab.get(e['abilityGameID'],str(e['abilityGameID']))
        if n=='Shaman':
            C[int(e['s'])].append(w)
            for r in e.get('classResources') or []:
                if r['type']==0: M[int(e['s'])]=r['amount']//1000
        elif any(x in w for x in('Barkskin','Survival','Bear Form','Frenzied','Feint','Defensive Stance','Die by','Rallying','Potion','Vial','Cloak','Reflection','Remove','Detox')): C[int(e['s'])].append(f'[{n} {w}]')
    for s in range(lo,hi): print(s,{n:round(H[s,n]) for n in('Monk-B','Shaman','Druid-','Warrio','Rogue-') if H[s,n]<101},'mana',M.get(s,''),', '.join(C[s]))
