import pickle,glob
from collections import Counter
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb'));A=D['actors'];g=lambda i:(A.get(i) or {}).get('gameID'); nm=lambda i:(A.get(i) or {}).get('subType')
    c=[e['timestamp'] for e in D['CastsE'] if e['abilityGameID']==1235548 and e['type']=='cast']
    ap=[(e['timestamp'],nm(e['targetID'])) for e in D['DebuffsF'] if e['abilityGameID']==1235549 and e['type']=='applydebuff']
    rm=[(e['timestamp'],nm(e['targetID'])) for e in D['DebuffsF'] if e['abilityGameID']==1235549 and e['type']=='removedebuff']
    dur=[]
    for t,n in ap:
        r=[x for x,m in rm if m==n and x>=t]; dur.append(round((min(r)-t)/1000,1) if r else None)
    print(p.split('/')[-1],'casts',len(c),'per cast',[len([1 for t,_ in ap if 0<=t-x<1500]) for x in c],'who',Counter(n for _,n in ap),'dur',dur)
    s=[(e['timestamp'],nm(e['targetID'])) for e in D['DamageTakenF'] if e['abilityGameID']==1235641]; print('   squall hits',s[:5])
    au=Counter((e['abilityGameID'],D['abil'].get(e['abilityGameID'])) for e in D['DebuffsF'] if e['type']=='applydebuff' and g(e.get('sourceID')) in(244100,244759,244696,241812,246404,247301)); print('   ',dict(au))
