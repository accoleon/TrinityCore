from ref import *
print({a:p['spec'] for a,p in pl.items()})
H=[a for a,p in pl.items() if 'Resto' in p['spec']][0]
ca=[e for e in ev("Casts") if e['sourceID']==H and e['type']=='cast' and e['s']>=0]
C=collections.Counter(ab.get(e['abilityGameID'])+' %d'%e['abilityGameID'] for e in ca); print(len(ca),C.most_common(40))
print('first cast keys',{k:v for k,v in ca[5].items()})
hl=ev("Healing"); D=collections.Counter(); O=collections.Counter(); T=collections.Counter()
for e in hl:
    if e['s']<0 or e['type']!='heal' and e['type']!='absorbed': continue
    n=ab.get(e['abilityGameID'],'?'); src=e['sourceID']; o=actors.get(src,{}).get('petOwner'); src=o or src
    sp=pl.get(src,{}).get('spec','other'); T[sp,e['type']]+=e['amount']; 
    if src==H: D[n]+=e['amount']; O[n]+=e.get('overheal',0) or 0
print({k:round(v/237.5/1e3,1) for k,v in T.items()})
print('healer k/s, overheal k/s'); 
for k,v in D.most_common(30): print(f"  {k:28} {v/237.5e3:7.1f} {O[k]/237.5e3:7.1f}")
