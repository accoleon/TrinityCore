"""spores.py WORKDIR : Toxic Spores 1234846 at The Hoardmonger per pull: ticks a minute and health lost a minute by role, logs beside ours."""
import collections as C,statistics as S,sys
from table import O,R
ROLE={'Blood':'tank','Brewmaster':'tank','Holy':'healer','Restoration':'healer'}
G=C.defaultdict(lambda:C.defaultdict(list))
for side,L in(('log',R),('ours',O)):
    for x in L:
        if x['boss']!='The Hoardmonger' or x['alive'][0][1]-x['alive'][0][0]<40: continue
        lo,hi=x['alive'][0]; m=(hi-lo)/60; e=[a for a in x['taken'] if a[2]==1234846 and lo<=a[0]<=hi]; mhp=max([a[5] for a in x['taken']] or [1])
        G[side,x.get('level') or x.get('key') or 24][x['run'],x.get('enc')].append((ROLE.get(x['spec'],'dealer'),x['spec'],len(e)/m,100*sum(a[3] for a in e)/max(mhp,1)/m, m, len({round(a[0]) for a in e})/m))
for k,P in sorted(G.items(),key=str):
    print(k,len(P),'pulls; party ticks/min',round(S.median(sum(a[2] for a in v) for v in P.values()),1),'health %/min summed',round(S.median(sum(a[3] for a in v) for v in P.values())),'length min',round(S.median(max(a[4] for a in v) for v in P.values()),1))
    for r in('tank','healer','dealer'):
        w=[a for v in P.values() for a in v if a[0]==r]
        if w: print('   ',r,'ticks/min',round(S.mean(a[2] for a in w),1),'health %/min',round(S.mean(a[3] for a in w),1),'% per tick',round(sum(a[3]*a[4] for a in w)/max(sum(a[2]*a[4] for a in w),1),2))
print('party dispels, Putrid Burst hits and Overflowing/Spoiled hits a minute')
DIS={4987:'Cleanse',213644:'Cleanse Toxins',383013:'Poison Cleansing Totem',218164:'Detox',115450:'Detox',2782:'Remove Corruption',77130:'Purify Spirit',51886:'Cleanse Spirit',122783:'Diffuse Magic',31224:'Cloak'}
B=C.defaultdict(C.Counter);M=C.Counter()
for side,L in(('log',R),('ours',O)):
    for x in L:
        lo,hi=x['alive'][0]
        if x['boss']!='The Hoardmonger' or hi-lo<40: continue
        k=side,x.get('level') or 24,x['spec']; M[k]+=(hi-lo)/60
        for c in x['casts']:
            s=next((v for v in c if v in DIS),None) if not isinstance(c,dict) else None
            if s: B[k][DIS[s]]+=1
        for e in x['taken']:
            if lo<=e[0]<=hi and e[2] in(1245593,1234846): B[k][{1245593:'burst hit',1234846:'spore tick'}[e[2]]]+=1
for k in sorted(M,key=str): print(k,round(M[k],1),'min',{a:round(b/M[k],2) for a,b in B[k].items()})
