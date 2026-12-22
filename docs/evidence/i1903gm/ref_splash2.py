"""Rune of Unleashed Fire in the references with no own damage event of the caster in the 300 ms before: the caster's last cast, and whether a cast that strikes no enemy is followed by a rune on an enemy."""
from reflib import *
import bisect
HELP={'Tiger Dash','Dash','Stampeding Roar',"Tiger's Fury",'Sprint','Blade Flurry','Roll the Bones','Adrenaline Rush','Evasion','Feint','Battle Shout','Avatar','Berserk','Barkskin','Defensive Stance','Recklessness','Shadow Dance','Symbols of Death','Metamorphosis','Shadow Blades','Survival Instincts','Regrowth','Crimson Vial','Cloak of Shadows',"Incarnation: Avatar of Ashamane"}
C=defaultdict(Counter)
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x);act,ab=r.master();pl=r.players()
    de=r.events("DamageTaken","Enemies",check=False);cf=r.events("Casts","Friendlies",check=False)
    rune=defaultdict(list);oth=defaultdict(list);casts=defaultdict(list)
    for e in de:
        s=e.get('sourceID')
        if s in pl: (rune if e.get('abilityGameID') in(1310209,1310088) else oth)[s].append(e['timestamp'])
    heal=defaultdict(int)
    for e in cf:
        if e['type']=='cast' and e.get('sourceID') in pl: casts[e['sourceID']].append((e['timestamp'],ab.get(e.get('abilityGameID'))))
    users={s for s in rune if len(rune[s])>20}
    for v in (rune,oth,casts): 
        for k in v: v[k].sort()
    for s in users:
        for t,n in casts[s]:
            if n not in HELP: continue
            i=bisect.bisect_left(rune[s],t-30);h=i<len(rune[s]) and rune[s][i]<=t+80
            j=bisect.bisect_left(oth[s],t-60);o=j<len(oth[s]) and oth[s][j]<=t+110
            C[n]['casts']+=1
            if not o: C[n]['casts, no own hit beside']+=1;C[n]['  with a rune on an enemy']+=h
for n,v in sorted(C.items(),key=lambda z:-z[1]['casts'])[:20]: print(n,dict(v))
print('ALL',sum(v['casts, no own hit beside'] for v in C.values()),sum(v['  with a rune on an enemy'] for v in C.values()))
