"""splitall.py: seconds a key with any number of creatures alive outside boss pulls and wipes, split per member by what cost the damage. A member's full rate at n creatures: its mean over the seconds it stood in reach and cast, by side.
Lost = full rate less dealt; a second a key = lost over the party's full rate at n.  Ours: dead, ground (an escape or a walk round open), drawing (chain begun, not standing), far (melee over 10 yd, others over 40 yd from the tank), idle (no cast in 3 s), casting."""
import pickle,math,bisect,collections as C,sys,lib
from gap import S,tot,deadset,wipes
from hold import al
SP=lib.SPECS; MEL=('Blood','Arms','Subtlety')
def load(k): return pickle.load(open(f'rgp/{k[2:]}.pkl','rb'))
def marks(k):
    P=load(k); mem=P['mem']; ev=P['ev']; walk=[False]*4000; gr={q:[False]*4000 for q in SP}; on={}
    b=None; heal=0
    for e in ev:
        t=int(e[0]); q=mem.get(e[1])
        if e[2]=='pull' and e[3]=='chain':
            r=e[4].get('result')
            if r=='begin': b=t
            elif r in('stand','end','cancel','abort') and b is not None:
                for i in range(max(0,b),min(3999,t+2)): walk[i]=True
                b=None
        if e[2]=='avoid' and e[3]=='hazard' and q in gr and t>=0:
            w=e[4]['what']
            if w in('ground','escape_again','front_arc') and q not in on: on[q]=t
            elif w=='clear' and q in on:
                a=on.pop(q)
                for i in range(a,min(3999,min(t,a+15)+1)): gr[q][i]=True
            elif w in('walk_round','walk_hold','walk_cross','strike_hold'):
                gr[q][t]=gr[q][min(3999,t+1)]=True
        if e[2]=='timeline' and e[3]=='enemy_heal': heal+=e[4].get('amount') or e[4].get('healed') or 0
    return walk,gr,heal
def run(ks,ours):
    st=[]   # (key,i,n,q,state,dmg)
    rate=C.defaultdict(lambda:[0,0]); 
    for k in ks:
        s=S[k]; D=deadset(s); W=[False]*(s.n+1)
        for a,b in wipes(s,D):
            for i in range(a,b): W[i]=True
        walk,gr,_=marks(k) if ours else ([False]*4000,{q:[False]*4000 for q in SP},0)
        cs={q:sorted(t for t,_ in s.s['c'].get(q,())) for q in SP}; pt={q:[x[0] for x in s.s['pos'][q]] for q in SP}
        at=lambda q,t:s.s['pos'][q][max(0,bisect.bisect(pt[q],t)-1)][1:]
        for i in range(s.n):
            n=al[k][i]
            if not n or s.inboss[i] or W[i]: continue
            for q in SP:
                d=s.dmg[q].get(i,0); m=i+.5; far=math.dist(at(q,m),at('Blood',m))
                mv=math.dist(at(q,i),at(q,i+1))
                j=bisect.bisect(cs[q],i-1); cast=j<len(cs[q]) and cs[q][j]<=i+2
                st0='dead' if q in D[i] else 'ground' if gr[q][i] else 'drawing' if walk[i] else 'far' if q!='Blood' and far>(10 if q in MEL else 40) else 'idle' if not cast else 'casting'
                st.append((k,i,n,q,st0,d,mv))
                if st0=='casting': r=rate[n,q]; r[0]+=1; r[1]+=d
    full={x:v[1]/v[0] for x,v in rate.items()}; P={n:sum(full.get((n,q),0) for q in SP) for n in range(1,17)}
    return st,full,P
if __name__=='__main__':
    L=run(['26968381','22980036'],False); out={}
    for nm,ks,ours in(('log +24',['26968381'],False),('log +21',['22980036'],False),('ours +24',[k for k in S if k[:3]=='rgb'],True),('ours +20',[k for k in S if k[:3]=='rga'],True)):
        st,full,P=run(ks,ours); m=len(ks); sec=C.Counter(); lost=C.defaultdict(C.Counter); N=C.defaultdict(C.Counter); byn=C.Counter()
        for k,i,n,q,x,d,mv in st:
            if q=='Blood': byn[n]+=1
            N[q][x]+=1; lost[q][x]+=(full.get((n,q),0)-d)/P[n]
        print('==',nm,'seconds a key',{n:round(byn[n]/m) for n in sorted(byn)},'total',round(sum(byn.values())/m),'full rate M/s',{n:round(P[n]/1e6,2) for n in P})
        for q in SP: print('   %-9s'%q,' | '.join('%s %.0f s lost (%d s in it)'%(x,lost[q][x]/m,N[q][x]/m) for x in('dead','ground','drawing','far','idle')),'| full k/s',[round(full.get((n,q),0)/1e3) for n in range(1,17)])
        print('   party    ',' | '.join('%s %.0f'%(x,sum(lost[q][x] for q in SP)/m) for x in('dead','ground','drawing','far','idle')))
