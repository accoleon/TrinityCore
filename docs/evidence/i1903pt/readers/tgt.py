# where ordered targets stand against the pack: share of the living creatures within 8 yd of the target, of the best creature, by role and target; dealer-seconds
from plib import *
T=C.defaultdict(lambda:[0,0,0,0,0])
for s in AR:
    for k,P in PR.items():
        m=P['m'][s]
        for r in P['sp']:
            if len(r[7])<8 or r[1]<0: continue
            o=order(m,r[0]);p=pos(m,r[0])
            if not o or not p: continue
            c=[u for u in r[7] if u[0]==o[1]['target_entry']]
            if not c:
                a=T[o[1]['role'],o[1]['target']+' (not in units)'];a[0]+=1;continue
            U=[(u[1],u[2]) for u in r[7]];f=lambda x,y:sum(d2(x,y,*u)<=8 for u in U)
            q=min(c,key=lambda u:d2(*p,u[1],u[2]));b=max(f(*u) for u in U)
            a=T[o[1]['role'],o[1]['target']];a[0]+=1;v=f(q[1],q[2]);a[1]+=v/len(U);a[2]+=b/len(U);a[3]+=v*2<b;a[4]+=(b-v)/len(U)
for k,a in sorted(T.items(),key=lambda z:-z[1][4]): print(k,'dealer s %.0f'%(a[0]/2),'share near target %.2f best %.2f'%(a[1]/a[0],a[2]/a[0]),'less than half: %.0f%% of time'%(100*a[3]/a[0]),'lost dealer s %.0f'%(a[4]/2))
