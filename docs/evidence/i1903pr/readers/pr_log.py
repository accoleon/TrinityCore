import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903pr/tree/docs/evidence/i1903ny/readers")
from logs import *
import bisect
N={1242860:"Maul",1297792:"Onsl",1297797:"Slam",1243011:"Fury"}
S={97462:'RC',31821:'AM',51052:'AMZ',98008:'SLT',108280:'HTT',740:'Tranq',62618:'Barrier',115310:'Revival',64843:'Hymn',196718:'Darkness',414660:'MassBarr',363534:'Rewind',374227:'Zephyr',359816:'DF',114052:'Asc'}
for r,k,f in runs():
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        casts=sorted((f.fs(e['timestamp'])-lo,N[e['abilityGameID']]) for e in f.events("Casts","Enemies",lo-1,hi) if e.get("sourceID") in ids and e["abilityGameID"] in N and (e["type"]=="begincast"))
        hp=sorted((x[0]-lo,100*x[4]/x[5]) for kk,v in f.positions().items() if kk.split('.')[0] in map(str,ids) for x in v if lo<=x[0]<=hi)
        T=[x[0] for x in hp]
        out=[]
        for e in f.events("Casts","Friendlies",lo-1,hi):
            if e.get('type')=='cast' and e['abilityGameID'] in S:
                t=f.fs(e['timestamp'])-lo; i=max(0,bisect.bisect(T,t)-1)
                prev=[c for c in casts if c[0]<=t]; nx=[c for c in casts if c[0]>t]
                out.append('%s@%.0f(%d%%) %s+%.1f'%(S[e['abilityGameID']],t,hp[i][1] if hp else -1,prev[-1][1] if prev else '-',t-prev[-1][0] if prev else 0)+(' %s-%.1f'%(nx[0][1],nx[0][0]-t) if nx else ''))
        print(r,k,'%.0fs'%(hi-lo),[ '%s%.0f'%(n[0],t) for t,n in casts]); print('     ','; '.join(out))
