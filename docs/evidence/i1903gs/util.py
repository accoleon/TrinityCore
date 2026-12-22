"""The Feral's casts of no damage in stands: health at the press, time from the damaging cast before to the one after, and what is pressed between."""
from common import *
from budget import HARM
sp='Feral'; tot=C.Counter(); lost=C.Counter(); ex=C.defaultdict(list)
for s in ours():
    h,big,W=crowd(s); p=[q for q,v in s['who'].items() if v==sp][0]
    hp={};H=[]
    for r in s['raw']['rows']:
        if r[1]==p and r[2]=='damage.taken' and 'health_after' in r[5]: H.append((r[0],r[5]))
    q=[c for c in s['P'] if c[1]==p]; 
    i=0
    while i<len(q):
        if q[i][3] in HARM[sp] or q[i][3] in OFF: i+=1; continue
        j=i
        while j<len(q) and (q[j][3] not in HARM[sp]): j+=1
        k=i-1
        while k>=0 and q[k][3] not in HARM[sp]: k-=1
        if any(a<=q[i][0]<b for a,b in W) and j<len(q) and k>=0:
            seq=[c[3] for c in q[k+1:j]]; dt=q[j][0]-q[k][0]
            key=' > '.join(x for x in seq if x not in('Skull Bash','Barkskin',"Tiger's Fury",'Survival Instincts','Incarnation: Avatar of Ashamane'))
            tot[key]+=1; lost[key]+=min(dt,30)-1; ex[key].append((s['name'],round(q[i][0]-W[0][0],1),round(dt,1)))
        i=j+1
z=sum(W[1]-W[0] for s in ours() for W in crowd(s)[2])
print('stand seconds',z)
for k,v in lost.most_common(40): print('%5.0f s lost %3d x %s   %s'%(v,tot[k],k,ex[k][:4]))
