from split import *
for run in sys.argv[1:]:
    lay,r,d,s,L=log(run); P=r.players(); m=[g for g,p in P.items() if p['spec']=='Mage-Arcane'][0]; ab=r.master()[1]
    R=[]
    for e in r.events('Buffs','Friendlies',-5,None,check=False):
        if e['targetID']==m and e['abilityGameID'] in (235450,342246,414658,55342): R.append((r.fs(e['timestamp']),e['type']+' '+ab.get(e['abilityGameID'],'')+f" {e.get('absorb','')}"))
    for e in r.events('Healing','Friendlies',-5,None,check=False):
        if e['type']=='absorbed' and e['targetID']==m and e['abilityGameID']==235450: R.append((r.fs(e['timestamp']),f"   absorbed {e['amount']} of {ab.get(e.get('extraAbilityGameID'),e.get('extraAbilityGameID'))}"))
    for e in r.events('Casts','Friendlies',-5,None,check=False):
        if e['sourceID']==m and e['abilityGameID'] in(235450,342245,342247,414658,55342,110959,45438): R.append((r.fs(e['timestamp']),f" CAST {ab.get(e['abilityGameID'])} hp {100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1)):.0f}"))
    print('##',run,s.boss)
    for t,x in sorted(R,key=lambda q:q[0]): print(f'{t:8.2f} {x}')
