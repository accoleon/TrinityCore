"""levelsim.py PKL...: a replay of the causeway with the damage as dealt, second by second, and the dealers' target chosen by the level rule: what the three damage dealers deal on the struck Warbringer above
what they deal on the other goes to the one the rule names (6 percent of the maximum); while both live each takes the rest as dealt; the other's share ends at its death. Estimate only: how long the second
outlives the first, as dealt and with the rule, with the party's damage on one creature unchanged (0.6 of it goes on to a second one beside it, as measured while both stood)."""
import pickle,sys,statistics as st
from cw import pack
D=('Arms','Subtlety','Elemental'); R=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); p=pack(d)
    if not p: continue
    cr,s,((a,A),(b,B))=p; N=int(B['dead']-s)+2; T=A['dead']-s
    deal={k:[0]*N for k in 'ab'}; oth={k:[0]*N for k in 'ab'}
    for t,m,n,i,v,tg,_ in d['done']:
        k='a' if tuple(tg)==a else 'b' if tuple(tg)==b else None; q=int(t-s)
        if k and 0<=q<N: (deal if m in D else oth)[k][q]+=v
    M=A['maxhp']; h=dict(a=M,b=M); on='a'; dead={}; flips=0
    for t in range(0,200):
        if t<int(T): x,y=deal['a'][t],deal['b'][t]; ex,cl=x-y,y; o=dict(a=oth['a'][t],b=oth['b'][t])
        else:
            tail=[deal['b'][u]+oth['b'][u] for u in range(int(T)+1,N-1)] or [6e5]; r=sum(tail)/len(tail); ex,cl=.4*r,.6*r; o=dict(a=0,b=0)
        live=[k for k in 'ab' if h[k]>0]
        if not live: break
        if on not in live: on=live[0]
        other=[k for k in live if k!=on]
        if other and h[other[0]]-h[on]>.06*M: on=other[0]; flips+=1
        for k in live: h[k]-=cl+(ex if k==on else 0)+o[k]
        for k in live:
            if h[k]<=0: dead[k]=t+1
    v=sorted(dead.values()); R.append((B['dead']-A['dead'],v[1]-v[0],B['dead']-s,v[1])); print(f"{d['name'][-3:]} as dealt: second +{R[-1][0]:.0f} s, dead at {R[-1][2]:.0f}; rule: second +{R[-1][1]} s, dead at {R[-1][3]}, {flips} turns")
print('median second later',*(round(st.median(r[i] for r in R),1) for i in (0,1)),'dead at',*(round(st.median(r[i] for r in R),1) for i in (2,3)))
