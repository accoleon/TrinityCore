"""tail.py RUN - seconds with one to three alive: how the fight they end began, how long they last, and what `pull.leftover` says in them"""
import sys; from lib import *
P=load(sys.argv[1]); R=load('ref')
def runs(G):
    """stretches of trash seconds with 1-3 alive: (from, to, the most alive in the 90 s before with no break of the fight, alive 10 s after)"""
    A=G['A']; act=set(G['act']); out=[]; cur=None
    for s in G['act']+[10**9]:
        low=s<10**9 and 0<len(A[s])<=3
        if low and cur and s-cur[1]<=2: cur[1]=s
        else:
            if cur:
                a,b=cur; q=a; pk=0
                while q>a-120 and (len(A.get(q,()))>0): pk=max(pk,len(A[q])); q-=1
                nx=next((j-b for j in range(b+1,b+120) if len(A.get(j,()))>3),None)
                out.append((a,b,pk,nx))
            cur=[s,s] if low else None
    return out
for lv,X in ((24,R),(20,{k:v for k,v in P.items() if v['level']==20}),(24,{k:v for k,v in P.items() if v['level']==24})):
    tot=C.Counter(); n=C.Counter(); L=C.Counter(); T=0; ln=C.defaultdict(list); W2=C.Counter(); gap=C.defaultdict(list)
    for p in X.values():
        G=grid(p); T+=len(G['act'])
        lo=[(s,d) for s,k,K,d in p['rows'] if K=='pull.leftover']
        for a,b,pk,nx in runs(G):
            c='pull of 1-3 alone' if pk<=3 else 'tail of 4-7' if pk<=7 else 'tail of 8+'
            tot[c]+=b-a+1; n[c]+=1; ln[c].append(b-a+1)
            if nx is not None: gap[c].append(nx)
            if b-a>=3:
                r=[d for s,d in lo if a-.5<=s<=b+1]
                last=None
                for s in range(a,b+1):
                    v=[d for q,d in lo if q<=s+1 and q>=a-2]
                    W2[(c,(v[-1]['result'],v[-1].get('why','')) if v else 'no row')]+=1
    print(f'\n+{lv} {len(X)} parties, {T/len(X):.0f} s of trash fight each; s with 1-3 alive a party:',{c:(round(tot[c]/len(X)),f'{n[c]/len(X):.1f} stretches',f'median {st.median(ln[c])} s') for c in tot},'next pack after (median s)',{c:st.median(v) for c,v in gap.items()})
    for c in tot: print('  ',c,[(k[1],round(v/len(X))) for k,v in W2.most_common(60) if k[0]==c][:14])
