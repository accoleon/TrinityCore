"""In the gaps with the target out of reach: how far the target is and whether a creature last seen (posture geometry of any member, 4 s old or less) or the tank's pack stands within reach."""
from common import *; from clean import window,causes
import bisect,math
for sp in('Arms','Outlaw','Feral'):
    n=C.Counter(); dd=[]; td=[]
    for s in ours():
        if not window(s): continue
        a0=window(s)[0]; T,O,L=causes(s,sp); p=[q for q,v in s['who'].items() if v==sp][0]; tk=[q for q,v in s['who'].items() if v=='Brewmaster'][0]
        P=C.defaultdict(list); G=[]
        for t,g,f,x,y,d in s['raw']['rows']:
            if x and g in(p,tk): P[g].append((t,x,y))
            if f=='spacing.posture' and d.get('what')=='geometry': G.append((t,d['target_guid'],d['target_x'],d['target_y']))
        def at(g,t):
            q=P[g]; i=bisect.bisect(q,(t,1e9,1e9)); return q[max(0,i-1)][1:]
        gt=[r[0] for r in G]
        for nme,rel,ex,k,_,_ in L:
            if 'out of reach: yes' not in k and k!='target out of reach' and k!='walk to a new target': continue
            for j in range(max(1,int(ex/.1))):
                t=a0+rel+j*.1; b=at(p,t); q=at(tk,t); dt=math.dist(b,q); td.append(dt); n['all']+=.1
                last={}
                for r in G[bisect.bisect(gt,t-4):bisect.bisect(gt,t+1)]: last[r[1]]=r[2:]
                near=min([math.dist(b,v) for v in last.values()] or [99])
                n['seen creature <6 yd']+=.1*(near<6); n['tank <5']+=.1*(dt<5); n['tank <8']+=.1*(dt<8); n['either']+=.1*(near<6 or dt<6)
    print(sp,{k:round(v,1) for k,v in n.items()},'tank distance quartiles',[round(x,1) for x in st.quantiles(td,n=4)])
