"""Every Cryo Surge 1239860 put on a member: ticks it took, seconds, what it took of its health, neighbours struck, the presses of the bearer and the healer in it. cryo.py [-v] DB|log"""
import sys,math,collections as C,statistics as st;from sides import *
from names import sn
v='-v' in sys.argv;Z=C.defaultdict(list)
for a in [x for x in sys.argv[1:] if x!='-v']:
    for S in ([log(r) for r in LOGS] if a=='log' else keys(a)):
        k='log' if a=='log' else S['route']+f" +{S['level']}";nm=lambda g:S['members'][g][0][:6]
        X=[x for x in S['taken'] if x[4]==1239871]
        if a=='log': A=[(t,g,u) for t,b,s,u,e,g in S['enemy'] if s==1239860 and b=='cast' and g in S['members']]
        else: A=[(e[0],e[1],None) for e in S['ev'] if (e[2],e[3])==('dispel','applied') and e[4].get('aura')==1239860]
        A=sorted(set(A));B=[]
        for q in A:
            if B and B[-1][1]==q[1] and q[0]-B[-1][0]<1: continue
            B.append(q)
        for i,(t,g,u) in enumerate(B):
            n=[]
            for x in X:
                if x[1]==g and t-.2<=x[0]<=t+12 and (not n or x[0]-n[-1][0]<2.6): n.append(x)
            mx=max([x[9] or 0 for x in n] or [0]) or max([p[4] for p in S['pos'].get(g,[(0,0,0,0,1)])[:50]]+[1])
            los=sum(x[5]+x[6] for x in n)/mx;oth=sum(1 for x in X if x[1]!=g and t<=x[0]<=t+(n[-1][0]-t if n else 0)+.2)
            alive=sum(1 for q in B if q is not B[i] and q[0]<=t<=q[0]+4);c=S.get('casts')
            pr=[(round(y[0]-t,1),nm(y[1]),sn(y[2])) for y in (c or [(e[0],e[1],e[4].get('spell'),0) for e in S['ev'] if (e[2],e[3])==('rotation','cast_verified')]) if t-.3<=y[0]<=t+6 and y[1] in(g,S['healer'])]
            Z[k].append((len(n),los,S['members'][g][2],n[-1][0]-t if n else 0,alive))
            if v and los>.75: print(f"{S['label']:12}{t:7.1f} {nm(g):7}{S['members'][g][2]:7}ticks {len(n)} loss {100*los:.0f}% for {n[-1][0]-t if n else 0:.1f}s others struck {oth} beside {alive} | "+', '.join(f'{p[1][:4]} {p[2]}@{p[0]}' for p in pr)[:300])
for k,z in Z.items():
    print(k,'put',len(z),'ticks median',st.median(x[0] for x in z),'p90',sorted(x[0] for x in z)[int(.9*len(z))],'loss median %.0f%% p90 %.0f%% max %.0f%%'%(100*st.median(x[1] for x in z),100*sorted(x[1] for x in z)[int(.9*len(z))],100*max(x[1] for x in z)),'over 75%%: %.1f%%'%(100*sum(x[1]>.75 for x in z)/len(z)),{r:sum(x[2]==r for x in z) for r in('tank','healer','dps')},'secs beside another',sum(x[4]>0 for x in z)/len(z))
