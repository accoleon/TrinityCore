"""pulvdmg.py SET...: from 10 s before to 8 s after each landing of Pulverize that follows a Tomb: M/s of the damage dealers, their yards to the Avatar and to the pack's middle, the tank's yards to the pack's middle, the Avatar's; first and later landings apart."""
import sys,math
from ev import *
from sec import at
from pair import pairs
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)]
def side(X):
    D=C.defaultdict(lambda:C.defaultdict(list));n=0
    for name,S in X:
        lo,hi,end=fight(S);first={}
        for r in S['dealt']:
            if r[5]>0: x=first.get(r[2]);first[r[2]]=(x[0] if x else r[0],r[0])
        dd=[g for g,m in S['members'].items() if m[2] not in('tank','healer')]
        for i,(w,ms,b,land,A) in enumerate(p for p in pairs(S) if p[3]<=hi+1):
            n+=1
            for s in range(-10,9):
                t=land+s;q=D[s];q['M/s'].append(sum(r[5] for r in S['dealt'] if r[1] in dd and t<=r[0]<t+1)/1e6)
                P=[p for p in(at(S,u,t+.5) for u,(a,z) in first.items() if a<=t<=z and u!=A) if p];a=at(S,A,t+.5);k=at(S,S['tank'],t+.5)
                q['creatures'].append(len(P))
                if not P or not a: continue
                c=(st.median(p[0] for p in P),st.median(p[1] for p in P));q['Avatar to the middle'].append(math.dist(a,c))
                if k: q['tank to the middle'].append(math.dist(k,c))
                for g in dd:
                    p=at(S,g,t+.5)
                    if p: q['dealer to the Avatar'].append(math.dist(p,a));q['dealer to the middle'].append(math.dist(p,c));q['dealer moves yd/s'].append(math.dist(p,at(S,g,t+1.5) or p))
    return n,D
for lab,X in(('logs +20..22',[x for x in L if int(x[0][-2:])<=22]),('logs',L),('ours',O)):
    n,D=side(X);print(lab,'landings',n);print('   %-24s'%'second from the landing',' '.join('%5d'%s for s in range(-10,9)))
    for k in('M/s','creatures','dealer to the Avatar','dealer to the middle','Avatar to the middle','tank to the middle','dealer moves yd/s'): print('   %-24s'%k,' '.join('%5.1f'%st.mean(D[s][k]) if D[s][k] else '    -' for s in range(-10,9)))
