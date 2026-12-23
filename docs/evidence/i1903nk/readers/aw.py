import pickle,collections as C
L=pickle.load(open('log.pkl','rb')); ab=L['ab']; sp=L['sp']
d=[e for e in L['DamageDone'] if e['abilityGameID'] in(432616,) and e['type']=='damage']; h=[e for e in L['Healing'] if e['abilityGameID']==441590 and e['type']=='heal']; b=[e for e in L['Healing'] if e['abilityGameID']==432607 and e['type']=='absorbed']; lw=[e for e in L['DamageDone'] if e['abilityGameID']==1239282]
def casts(v):
    n=0;p=-9
    for t in sorted(e['t'] for e in v):
        if t-p>.04:n+=1
        p=t
    return n
g=[e['t'] for e in L['Buffs'] if e['abilityGameID']==414193 and e['type'] in('applybuff','applybuffstack')]
print('weapon damage hits',len(d),'casts',casts(d),'heal hits',len(h),'casts',casts(h),'bulwark absorbs',len(b),'gains',len(g))
near=lambda t,v:any(-.08<=t-e['t']<=.12 for e in v); c=C.Counter((near(t,d),near(t,h),near(t,b)) for t in g); print('gain beside (damage, heal, bulwark)',c)
aw=[e['t'] for e in L['Casts'] if e['abilityGameID']==31884 and e['type']=='cast']; print('gain within .5 s of Avenging Wrath',sum(any(abs(t-x)<.5 for x in aw) for t in g),len(aw))
