import lib,math,bisect,collections as C
S=lib.load('S.pkl')
def run(k,a,b,st=4):
    s=S[k]; P=s.s['pos']
    def at(q,t):
        v=P[q]; i=bisect.bisect([x[0] for x in v],t)-1; return v[max(0,i)][1:]
    print(k); prev=None
    for t in range(a,b,st):
        T=at('Blood',t+st/2); al=s.alive.get(t+st//2,()); c=C.Counter(s.ent[g]%10000 for g in al)
        print(t,'T(%.0f,%.0f)'%T,'step %.0f'%(math.dist(prev,T) if prev else 0),' '.join('%s %2.0fyd %.1f'%(q[:2],math.dist(at(q,t+st/2),T),sum(s.dmg[q].get(i,0) for i in range(t,t+st))/st/1e6) for q in('Blood','Arms','Subtlety','Elemental','Holy')),'| %d alive'%len(al),dict(c)); prev=T
import sys
run(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]) if len(sys.argv)>4 else 4)
