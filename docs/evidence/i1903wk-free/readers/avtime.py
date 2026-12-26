"""avtime.py SET...: by 10 s from the Avatar's first blow: party M/s, creatures alive, creatures within 8 yd of the tank, targets a damage stamp of the area spells, share of the dealers' seconds over 8 yd from the pack's middle,
share of members in the storm, M/s by specialization; logs at +20 to +22, all logs, ours."""
import sys,math
from ev import *
from sec import at
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)]
SPN={'250':'Blood','65':'Holy','71':'Arms','262':'Elemental','261':'Subtlety'}
def side(X):
    B=C.defaultdict(lambda:C.defaultdict(list))
    for n,S in X:
        lo,hi,end=fight(S);first={};last={}
        for r in S['dealt']:
            if r[5]>0: first.setdefault(r[2],r[0]);last[r[2]]=r[0]
        for b in range(0,int(end-lo),10):
            a=lo+b;D=[r for r in S['dealt'] if a<=r[0]<a+10 and r[5]>0];q=B[b]
            q['M/s'].append(sum(r[5] for r in D)/1e7);T=at(S,S['tank'],a+5);al=[u for u in first if first[u]<=a+5<=last[u] and S['unit'].get(u,(0,))[0]!=246591];q['alive'].append(len(al))
            q['tomb share'].append(sum(r[5] for r in D if r[3]==246591)/max(1,sum(r[5] for r in D)))
            P=[p for p in(at(S,u,a+5) for u in al) if p]
            if T and P: q['within 8 of the tank'].append(sum(math.dist(p,T)<=8 for p in P));q['share with place'].append(len(P)/max(1,len(al)))
            if P:
                c=(st.median(p[0] for p in P),st.median(p[1] for p in P))
                for g,m in S['members'].items():
                    if m[2] in('tank','healer'): continue
                    p=at(S,g,a+5)
                    if p: q['dealer to middle yd'].append(math.dist(p,c))
            for g,m in S['members'].items():
                s=str(m[1]).split('-')[-1];s=SPN.get(s,s)
                if s in('Blood','Holy','Arms','Elemental','Subtlety'): q[s].append(sum(r[5] for r in D if r[1]==g)/1e7)
    return B
S3=(('logs +20..22',side([x for x in L if int(x[0][-2:])<=22])),('logs all',side(L)),('ours',side(O)))
for k in('M/s','alive','within 8 of the tank','share with place','dealer to middle yd','tomb share','Subtlety','Arms','Elemental','Blood','Holy'):
    print(k)
    for n,B in S3: print('   %-13s'%n,' '.join('%5.2f'%st.mean(B[b][k]) if B[b][k] else '    -' for b in range(0,130,10)))
print('fights with the pack alive',[(n,[len(B[b]['M/s']) for b in range(0,130,10)]) for n,B in S3])
