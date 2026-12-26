"""How far each member stood from the Avatar as Glacial Tomb landed and as Pulverize struck, and the last tick on it. tombplace.py DB|log"""
import sys,math,collections as C,statistics as st;from sides import *
Q=C.defaultdict(list);F=C.Counter()
for a in sys.argv[1:]:
    for S in ([log(r) for r in LOGS] if a=='log' else keys(a)):
        k='log' if a=='log' else 'blood' if S['route']=='blood' else 'ours'
        ro=lambda g:{'tank':'tank','healer':'healer'}.get(S['members'][g][2]) or ('ranged' if str(S['members'][g][1]) in('Mage-Arcane','Warlock-Demonology','62','266','262') else 'melee')
        def at(V,t,l=1.2):
            c=[x for x in V if abs(x[0]-t)<=l];return min(c,key=lambda x:abs(x[0]-t)) if c else None
        T=[x for x in S['taken'] if x[4]==1241464]
        if a=='log': L=[(t,u) for t,b,s,u,e,g in S['enemy'] if s==1241463 and b=='cast']
        else:
            L=[]
            for x in sorted(T):
                if not L or x[0]-2-L[-1][0]>12: L.append((x[0]-2,x[2]))
        for t,u in L:
            A=at(S['pos'].get(u,[]),t+.3,6)
            if not A: continue
            r=[]
            for g in S['members']:
                p=at(S['pos'].get(g,[]),t+.2,2);e=at(S['pos'].get(u,[]),t+7.9,4) or A;q=at(S['pos'].get(g,[]),t+8,2)
                tk=[x[0]-t for x in T if x[1]==g and t<=x[0]<t+14]
                if p:
                    d=math.dist(p[1:3],A[1:3]);Q[k,ro(g),'land'].append(d);r.append(f"{ro(g)[:3]} {d:.0f}/{math.dist(q[1:3],e[1:3]) if q else -1:.0f}yd tomb<{max(tk or [0])+1:.0f}s")
                    if max(tk or [0])>=6: Q[k,ro(g),'long'].append(d);F[k,ro(g)]+=1
            if a=='log': print(S['label'],round(t,1),' | '.join(r))
for k,v in sorted(Q.items()): print(k,len(v),'median %.1f'%st.median(v),'deciles',[round(x) for x in st.quantiles(v,n=10)] if len(v)>1 else v,'beyond 12 yd %.0f%%'%(100*sum(x>12 for x in v)/len(v)))
