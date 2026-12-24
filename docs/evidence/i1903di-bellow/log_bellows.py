# log_bellows.py LOGS.pkl: the logged healers and members at each bellow: strike, ticks, lowest health in the 8 s after, the healer's cooldowns near it
import pickle,sys,collections as C
L=pickle.load(open(sys.argv[1],'rb')); K=('Astral Shift','Healing Tide','Spirit Link','Divine Shield','Divine Protection','Aura Mastery','Soulcoil','Lay on Hands','Ascendance','Potion','Antivenom','Healthstone','Guardian Spirit')
low=C.defaultdict(list)
for r in L:
    if not r.get('heal'): continue
    n=lambda a:r['ab'].get(a) or str(a)
    T=sorted((e for e in r['taken'] if e['type']=='damage' and e['targetID'] in r['spec']),key=lambda e:e['t'])
    B=[]
    for e in T:
        if e['abilityGameID'] in(1234681,1235125) and not e.get('tick') and (not B or e['t']-B[-1]>20): B.append(e['t'])
    print('== log',r['run'],'length',r.get('dur'))
    for b in B:
        for h,s in sorted(r['spec'].items(),key=lambda x:x[1] not in('Restoration','Holy')):
            m=[e for e in T if e['targetID']==h and b-.5<=e['t']<b+9.5]
            if not m: continue
            mx=next((e['maxHitPoints'] for e in m if e.get('maxHitPoints')),None)
            if not mx: continue
            p=lambda e:round(100*(e['amount']+e.get('absorbed',0))/mx)
            st=[p(e) for e in m if e['abilityGameID'] in(1234681,1235125) and not e.get('tick')]; tk=[p(e) for e in m if e['abilityGameID'] in(1234681,1235125) and e.get('tick')]
            lo=min((100*e['hitPoints']/mx for e in m if e.get('hitPoints') is not None and e['t']<b+8),default=None)
            healer=s in('Restoration','Holy'); 
            if lo is not None: low[(healer,b>=160)].append(lo)
            u=[(round(e['t']-b,1),n(e['abilityGameID'])) for e in r['cast'] if e['sourceID']==h and b-12<=e['t']<b+8 and any(k in n(e['abilityGameID']) for k in K)]
            print(f"  {b:6.1f} {s[:12]:12} strike {st} ticks {tk} lowest {None if lo is None else round(lo)} {u}")
for (h,l),v in sorted(low.items()): v.sort(); print('healer' if h else 'others','from 160 s' if l else 'before 160 s','lowest health median',round(v[len(v)//2]),'worst',round(v[0]),'n',len(v))
