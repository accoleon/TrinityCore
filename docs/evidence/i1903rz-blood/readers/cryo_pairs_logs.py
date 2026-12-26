"""Every logged healer's dispel of Cryo Surge while another member carried one too: seconds left on the one it took and on the others, health of each at its last tick."""
import pickle,glob,collections as C
DISPEL={527,77130,4987,88423,115450,360823}
n=C.Counter()
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903ph/work/log*.pkl')):
    o=pickle.load(open(f,'rb'));pl=o['pl'];run=f.split('/')[-1][3:-4];h=next(g for g,p in pl.items() if p['role']=='healer')
    T=[e for e in o['ev']['DamageTaken','Friendlies'] if e['type']=='damage' and e.get('abilityGameID')==1239871 and e.get('targetID') in pl]
    P=sorted((e['s'],e['targetID']) for e in o['ev']['Casts','Enemies'] if e['type']=='cast' and e['abilityGameID']==1239860 and e.get('targetID') in pl)
    D=[(e['s'],e['targetID']) for e in o['ev']['Casts','Friendlies'] if e['type']=='cast' and e['sourceID']==h and e['abilityGameID'] in DISPEL and e.get('targetID') in pl]
    iv=[]
    for t,g in P:
        tk=[e['s'] for e in T if e['targetID']==g and t-.2<=e['s']<=t+10.4];dis=[d for d,q in D if q==g and t<=d<=t+10]
        iv.append((t,min(dis) if dis else (max(tk) if tk else t),g))
    hp=lambda g,d:next((round(100*e['hitPoints']/e['maxHitPoints']) for e in reversed(T) if e['targetID']==g and e['s']<=d+.05 and d-e['s']<3 and e.get('maxHitPoints')),None)
    for d,g in D:
        al=[i for i in iv if i[0]<=d and i[1]>=d-.05];me=[i for i in al if i[2]==g];ot=[i for i in al if i[2]!=g]
        if not me: continue
        n['dispels']+=1
        L=10-(d-me[0][0]);n['left under 4 s']+=L<4
        if ot:
            n['with another']+=1;big=max(10-(d-i[0]) for i in ot);n['took the one with more left' if L>big+.5 else 'took the one with less left' if L<big-.5 else 'alike']+=1
            print(run,round(d,1),'took',pl[g]['role'],'left %.1f'%L,'hp',hp(g,d),'| others',[(pl[i[2]]['role'],'left %.1f'%(10-(d-i[0])),hp(i[2],d)) for i in ot])
print(dict(n))
