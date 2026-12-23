import json,sys,numpy as np; sys.path.insert(0,'/tmp/i1378j-w/tools')
from fit import seq
from collections import Counter
g='normal' if len(sys.argv)<2 else sys.argv[1]
CUT=set('irVzMHt9Olc vq0TmMReW-k Syn_wsGuUqw vxPiVeuNlcI lFMV6rMXPRY 5oMf8uCyXhY IKIC0psF6GU WPXRBw94VYk'.split())
import os; N=[];D=[];G=[];AN=[];tt=ta=0
for v in open(f'/tmp/i1378j-w/{g}.txt').read().split():
    if not os.path.exists(f'lab/{v}.json'): continue
    ev,st,rev=seq(v)
    if not ev: print(v,'no event read'); continue
    amb=[e[0] for e in json.load(open(f'lab/{v}.json'))['events'] if e[1]=='AMB' and (not rev or e[0]<rev)]
    c=Counter(e[1] for e in ev)
    s=''; p=0
    for (t,k,q),z in zip(ev,st): s+=f" {t:g}{k}{'' if q=='seen' else '*'}"+('' if z==p else {1:'|warm',2:'|hot',3:'|full'}[z]); p=z
    print(v,'cut' if v in CUT else 'whole',f'events {len(ev)}',f'first-to-full {(rev or ev[-1][0])-ev[0][0]:.0f}s',dict(c),'ambush at',amb,'::',s)
    if v in CUT: continue
    N.append(len(ev)); D.append((rev or ev[-1][0])-ev[0][0]); G+=[b[0]-a[0] for a,b in zip(ev,ev[1:])]; AN.append(len(amb))
    last=-999
    for t,k,q in ev:
        if k=='T' and not any(0<t-a<180 for a in amb if a<t-1): tt+=1; ta+=any(-1<=a-t<=3 for a in amb)
print('SUMMARY hunts',len(N),'events min/median/max',min(N),np.median(N),max(N),'seconds',min(D),np.median(D),max(D),'gap',np.percentile(G,[25,50,75]),'ambushes',Counter(AN),'traps with no ambush in the 180 s before',tt,'of them ambushed at once',ta)
