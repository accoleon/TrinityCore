import pickle,collections as C,statistics as st
L=pickle.load(open('log.pkl','rb')); sp=L['sp'];H=8
ab=C.defaultdict(list); n=C.Counter()
print(C.Counter(e['type'] for e in L['Healing']))
for e in L['Healing']:
    if e['type']=='absorbed' and e['abilityGameID'] in(432607,): ab[sp.get(e['targetID'])].append(e['amount'])
for b in L['Buffs']:
    if b['abilityGameID']==432496 and b['type'] in('applybuff','refreshbuff'): n[sp.get(b['targetID'])]+=1
for k,v in ab.items(): print('bulwark absorbed',k,sum(v)//1000,'k in',n[k],'bearings =',sum(v)//1000//max(n[k],1),'k each')
print('armament procs by source unit', C.Counter((e['abilityGameID'],sp.get(e['targetID'])) for e in L['Healing'] if e['abilityGameID']==441590).most_common(6))
for s in (53563,156910,1244893,1245369): print(L['ab'].get(s),C.Counter((b['type'],sp.get(b['targetID'])) for b in L['Buffs'] if b['abilityGameID']==s))
for s in (19750,85673,82326,20473): 
    print(L['ab'][s],C.Counter(sp.get(e.get('targetID'),'enemy') for e in L['Casts'] if e['sourceID']==H and e['type']=='cast' and e['abilityGameID']==s))
