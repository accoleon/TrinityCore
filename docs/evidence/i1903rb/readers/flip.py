"""flip.py: target flips: a member's target.assist attack rows less than 0.05 s after the one before with another target; streaks, by pair of reasons"""
from lib import *
import re
T=C.Counter(); D=C.Counter(); per=C.Counter()
for s,k in KEYS:
    P=load(s,k); last={}
    streak={}
    for e in P['ev']:
        if e[2]=='target' and e[3]=='assist' and e[4].get('what')=='attack':
            d=e[4]; r=re.sub(r'\d+','N',d.get('reason',''))[:34]; g=e[1]; L=last.get(g)
            if L and e[0]-L[0]<.05 and L[1]!=(d.get('target'),r):
                key=(tuple(sorted((L[1][1],r)))); T[key]+=1
                q=streak.get(g)
                if q and e[0]-q[1]<.3: q[1]=e[0]; q[2]+=1
                else:
                    if q and q[2]>5: D[q[3]]+=q[1]-q[0]; per[s,k,P['mem'][g]]+=q[1]-q[0]
                    streak[g]=[L[0],e[0],1,key]
            last[g]=(e[0],(d.get('target'),r))
for x,n in T.most_common(10): print(n,'flips',round(D[x],1),'s in streaks',x)
print({str(k):round(v,1) for k,v in per.most_common(12)})
