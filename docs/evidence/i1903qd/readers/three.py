import pickle,sys,collections as C,statistics as S,json;sys.path.insert(0,'readers')
from mj import load
fr=C.defaultdict(list);un=C.defaultdict(list);mh=C.defaultdict(set)
print('LOGS: member with 3 throws in a set')
low=C.defaultdict(list)
NB=C.Counter()
for r in pickle.load(open('../../i1903nu/logs.pkl','rb')):
    sp=r['spec']; ab=r['ab']
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    for e in r['taken']:
        if e['abilityGameID']==1234734 and e['type']=='damage' and e['targetID'] in sp and e.get('maxHitPoints'):
            f=(e.get('amount',0)+e.get('absorbed',0))/e['maxHitPoints']; fr[sp[e['targetID']]].append(f); mh[sp[e['targetID']]].add(e['maxHitPoints'])
            if e.get('unmitigatedAmount'): un[sp[e['targetID']]].append((e.get('amount',0)+e.get('absorbed',0))/e['unmitigatedAmount'])
    for k,s in enumerate(sup):
        for g,n in sp.items():
            hs=[e for e in r['taken'] if e['targetID']==g and e['type']=='damage' and s-1<=e['t']<=s+16]
            th=[e for e in hs if e['abilityGameID']==1234734]
            if th and any(e.get('maxHitPoints') for e in hs): low[(n,len(th))].append(min(e['hitPoints']/e['maxHitPoints'] for e in hs if e.get('maxHitPoints')))
            if len(th)<3: continue
            bf=[[ab.get(int(x)) for x in e.get('buffs','').split('.') if x] for e in th]
            c=[(round(e['t']-s,1),ab.get(e['abilityGameID'],e['abilityGameID'])) for e in r['cast'] if e['sourceID']==g and e['type']=='cast' and s-4<=e['t']<=s+8]
            print(r['run'],k+1,n,'frac',[round((e['amount']+e.get('absorbed',0))/e.get('maxHitPoints',9e9),2) for e in th],'hp',[round(e.get('hitPoints',0)/e.get('maxHitPoints',9e9),2) for e in th],'casts',c[:14])
print('LOG frac of max per throw')
for n in fr: print(n,len(fr[n]),'med %.2f min %.2f max %.2f'%(S.median(fr[n]),min(fr[n]),max(fr[n])),'taken/unmit %.2f'%S.median(un[n]),'max hp',min(mh[n]),max(mh[n]))
print('LOG lowest health within 16 s of the cast by throws taken')
for k,v in sorted(low.items()): print(k,len(v),'median %.2f min %.2f'%(S.median(v),min(v)))
