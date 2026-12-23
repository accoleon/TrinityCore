"""left.py: Arms' lost seconds while the tank gathers: where the creature it strikes stands (to the tank, and 2 s later), and whether the best cluster is round the tank."""
import pickle,bisect,collections as C,math,ev
from far3 import S,at
from off import packs
sec=pickle.load(open('off.pkl','rb'))
for g in('rga','rgb'):
    A=C.Counter(); n=0; D=[]
    for k in sorted({r[0] for r in sec[g]}):
        P=packs(k); T=[p[0] for p in P]; x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood'])
        for r in sec[g]:
            if r[0]!=k or r[4]<=.05: continue
            t=r[1]; j=min(len(P)-1,bisect.bisect_left(T,t))
            if P[j][2].get('stand'): continue
            a,b=at(pa,t),at(pb,t); U=P[j][1]
            j2=min(len(P)-1,bisect.bisect_left(T,t+2)); U2=P[j2][1]; b2=at(pb,t+2)
            if not(a and b and b2): continue
            near=[u for u in U if math.dist(a,u[1:])<=10]
            c=max(U,key=lambda u:sum(math.dist(u[1:],v[1:])<=10 for v in U)); ca=math.dist(a,c[1:]); cb=math.dist(b,c[1:])
            nt=sum(math.dist(b,u[1:])<=12 for u in U)
            A[('cluster round the tank' if cb<=12 else 'cluster behind the tank' if ca<cb else 'cluster ahead/aside', 'cluster to Arms '+('<15' if ca<15 else '15-25' if ca<25 else '25+'), 'Arms has '+('0' if not near else '1-2' if len(near)<3 else '3+'))]+=r[4]
            D.append((len(U),r[9],r[8]))
    print(g,round(sum(A.values()),1)); [print('   ',a,round(b,1)) for a,b in A.most_common(12)]
    print('   mean creatures',sum(d[0] for d in D)/len(D),'best',sum(d[1] for d in D)/len(D),'reached',sum(d[2] for d in D)/len(D))
