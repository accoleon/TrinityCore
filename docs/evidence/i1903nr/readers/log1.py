import pickle,collections as C,statistics as st
L=pickle.load(open('log.pkl','rb')); sp=L['sp']; H=8
cs=[e for e in L['Casts'] if e['sourceID']==H and e['type']=='cast']
print(cs[100]); print(C.Counter(tuple(r['type'] for r in e.get('classResources',[])) for e in cs))
T=lambda e: sp.get(e.get('targetID'),L['A'].get(e.get('targetID'),{}).get('name') if e.get('targetID',-1)>0 else None)
for s in (432459,432472):
    x=[e for e in cs if e['abilityGameID']==s]; print(s,len(x),C.Counter(T(e) for e in x),[round(e['t']) for e in x])
t=sorted(e['t'] for e in cs if e['abilityGameID'] in (432459,432472)); print('gaps',[round(b-a,1) for a,b in zip(t,t[1:])])
for s in (432496,432502,1239002,1239091,54149,223819,414273,31884,414193):
    b=[e for e in L['Buffs'] if e['abilityGameID']==s]; print(s,L['ab'].get(s),C.Counter((e['type'],sp.get(e['targetID'])) for e in b))
for s in (432459,432472):
    B={432459:432496,432472:432502}[s]
    for e in cs:
        if e['abilityGameID']==s: print(round(e['t'],1),s,'cast on',T(e),'buffs',[(b['type'][:9],sp.get(b['targetID']),round(b['t']-e['t'],2)) for b in L['Buffs'] if b['abilityGameID']==B and -.2<=b['t']-e['t']<=.4], [ (r['type'],r['amount']) for r in e.get('classResources',[])])
