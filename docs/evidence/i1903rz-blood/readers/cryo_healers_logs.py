"""Every dispel a logged healer cast while it carried Cryo Surge 1239860 itself: whom it dispelled, the seconds each bearer had carried it, health then.
A bearer: Cryo Surge's cast on it by Glacial Revenant, until the healer's dispel on it or its last tick 1239871, at most 10 s."""
import pickle,glob,collections as C
DISPEL={527:'Purify',77130:'Purify Spirit',4987:'Cleanse',88423:"Nature's Cure",115450:'Detox',360823:'Naturalize',32375:'Mass Dispel',2782:'Remove Corruption',475:'Remove Curse',51886:'Cleanse Spirit',1044:'BoF',642:'Divine Shield',20594:'Stoneform',31224:'Cloak',45438:'Ice Block',8122:'x'}
tot=C.Counter()
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903ph/work/log*.pkl')):
    o=pickle.load(open(f,'rb'));pl=o['pl'];run=f.split('/')[-1][3:-4];h=next(g for g,p in pl.items() if p['role']=='healer')
    T=[e for e in o['ev']['DamageTaken','Friendlies'] if e['type']=='damage' and e.get('abilityGameID')==1239871 and e.get('targetID') in pl]
    P=[(e['s'],e['targetID']) for e in o['ev']['Casts','Enemies'] if e['type']=='cast' and e['abilityGameID']==1239860 and e.get('targetID') in pl]
    D=[(e['s'],e.get('targetID',h) if e.get('targetID') in pl else h,e['abilityGameID']) for e in o['ev']['Casts','Friendlies'] if e['type']=='cast' and e['sourceID']==h and e['abilityGameID'] in DISPEL and e['abilityGameID'] not in(1044,642,8122)]
    iv=[]
    for t,g in sorted(P):
        tk=[e['s'] for e in T if e['targetID']==g and t-.2<=e['s']<=t+10.4]
        dis=[d for d,q,s in D if q==g and t<=d<=t+10]
        end=min(dis) if dis else (max(tk) if tk else t)
        iv.append((t,end,g,len([x for x in tk if x<=end+.2])))
    hc=[i for i in iv if i[2]==h]
    print(run,pl[h]['spec'],'surges',len(iv),'on the healer',len(hc),'dispels',len(D))
    for t,e,g,n in hc:
        with_=[(round(t2-t,1),round(e2-t2,1),pl[q]['role']) for t2,e2,q,_ in iv if q!=h and t2<=e and e2>=t]
        seq=[(round(d-t,2),pl[q]['spec'],DISPEL[s]) for d,q,s in D if t-8<=d<=t+10.2]
        hp=[(round(x['s']-t,1),x.get('amount',0),round(100*x['hitPoints']/x['maxHitPoints'])) for x in T if x['targetID']==h and t-.2<=x['s']<=t+10.4 and x.get('maxHitPoints')]
        print(f'   {t:7.1f} healer carried {e-t:.1f}s ticks {n} | others (start, length) {with_} | healer dispels {seq} | health {[z[2] for z in hp]}')
