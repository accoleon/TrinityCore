import pickle,statistics as st,collections as C
from tl import N; from gcd import SETS,OFFG
print('interval between two global cooldowns, 0-40 s: count, median, sum over 1.0 by size (s)')
for f,s in SETS.items():
    for k in pickle.load(open(f+'.pkl','rb')).values():
        if k['name'] not in s: continue
        g=[g for g,x in k['members'].items() if x=='Feral'][0]; t0=s[k['name']]
        S=sorted((r[0]-r[5].get('read_ms',300)/1000-t0,N.get(r[5]['spell'],str(r[5]['spell']))) for r in k['rows'] if r[1]==g and r[2] in('rotation.cast_verified','rotation.cast_unverified') and r[5].get('why')!='cancelled_by_core')
        S=[x for x in S if x[1] not in OFFG and -2<x[0]<41]
        iv=[(b[0]-a[0],a,b) for a,b in zip(S,S[1:])]
        sh=[x for x in iv if x[0]<.9]
        print(f,k['name'],len(iv),round(st.median(x[0] for x in iv),2),'small %.1f mid %.1f big %.1f'%(sum(x[0]-1 for x in iv if x[0]<=1.1),sum(x[0]-1 for x in iv if 1.1<x[0]<=1.35),sum(x[0]-1 for x in iv if x[0]>1.35)),'start',round(S[0][0],1),[(x[1][1],x[2][1],round(x[0],2)) for x in iv if 1.1<x[0]<=1.7][:7])
