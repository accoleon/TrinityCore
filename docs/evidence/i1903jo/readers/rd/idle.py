"""idle.py PKL: the healer's gaps over 2.2 s between casts from -3 to +60, and the rows inside them."""
from common import *
import collections
D=pickle.load(open(sys.argv[1],'rb'))
R=pickle.load(open('ref.pkl','rb')); R=R.get('ref',R)
def times(P):
    t=[x[0] for x in P['casts'] if x[1]=='healer' and -3<=x[0]<60 and x[2]!=379]
    t+=[x[0] for x in P.get('other',[]) if x[1]=='healer' and -3<=x[0]<60 and x[2]=='rotation.cast' and x[3].get('what') in('cast','moving_cast')]
    return sorted(set(round(v,1) for v in t))
tot=collections.Counter()
def gaps(T): return [(a,b) for a,b in zip(T,T[1:]) if b-a>2.2]
print('ref idle s',round(sum(b-a-1.5 for a,b in gaps(times(R))),1),'casts',len(times(R)))
for s,P in D.items():
    T=times(P); dead=[t for t,m,_ in P.get('deaths',[]) if m=='healer']
    G=[g for g in gaps(T) if not dead or g[1]<dead[0]]
    print(s,'idle s',round(sum(b-a-1.5 for a,b in G),1),[(a,round(b-a,1)) for a,b in G][:12])
    for a,b in G:
        for x in P['other']:
            if x[1]=='healer' and a+0.3<x[0]<b-0.1: tot[(x[2],str(x[3].get('what') or x[3].get('reason') or x[3].get('why') or x[3].get('kind') or '')[:36])]+=1
print(tot.most_common(24))
