import pickle,collections as C,math,bisect,statistics as st
W='/home/accoleon/wowmidnight-runtime/evidence/i1903jq/work/'
MEL=('Feral','Arms','Outlaw'); ALL=('Feral','Arms','Outlaw','Brewmaster')
def load(n): return pickle.load(open(W+n+'.pkl','rb'))
def grid(P,hi=None):
    """second by second: A (creatures alive and in the fight: from the first to the last row that names them), S[spec] (struck within 2 s either side), D[spec] damage of the second,
    act (trash seconds the party strikes in)"""
    hi=hi or 1e9; first={};last={}
    def see(u,s): first[u]=min(first.get(u,1e9),s); last[u]=max(last.get(u,-1),s)
    S={k:C.defaultdict(set) for k in ALL+('Restoration',)}; D={k:C.Counter() for k in S}; U=C.defaultdict(set); boss=set()
    seen=C.defaultdict(list)
    for s,k,u,a,b,sp in P['dmg']:
        if s>=hi: break
        seen[u].append(s); i=int(s)
        for j in range(i-2,i+2): S[k][j].add(u); U[j].add(u)
        D[k][i]+=a
        if b:
            for j in range(i-3,i+4): boss.add(j)
    for s,k,u,a,kd,sp in P['taken']:
        if s<hi: seen[u].append(s)
    A=C.defaultdict(set); K=P['kill']
    for u,v in seen.items():
        v.sort(); end=K.get(u)
        # one stay a run of rows less than 20 s apart: a creature that returned home and came again is two
        a=v[0]; p=a
        for x in v[1:]+[1e9]:
            if x-p>20:
                e=min(p,end) if end and end>=a else p
                for j in range(int(a),int(e)+1): A[j].add(u)
                a=x
            p=x
    dead={k:[(a,b) for a,b in P['dead'].get(k,())] for k in S}
    act=sorted(s for s in U if U[s] and s not in boss and s<hi and s>=0)
    isdead=lambda k,s: any(a<=s<b for a,b in dead[k])
    return dict(A=A,S=S,D=D,U=U,act=act,boss=boss,dead=isdead)
def price(G,k):
    """damage a second of this side's spec by struck count: means of the counts, widened to 25 s of data, never falling"""
    B=C.defaultdict(list)
    for s in G['act']:
        if not G['dead'](k,s): B[len(G['S'][k][s])].append(sum(G['D'][k][j] for j in range(s-1,s+2))/3)
    out=[0]; m=max(B)
    for n in range(1,m+1):
        w=0; v=[]
        while len(v)<25 and w<12: v=[x for q in range(n-w,n+w+1) if q>0 for x in B.get(q,())]; w+=1
        out.append(max(out[-1],st.mean(v)))
    return lambda n: out[min(int(n),m)]+(n-int(n))*(out[min(int(n)+1,m)]-out[min(int(n),m)])
